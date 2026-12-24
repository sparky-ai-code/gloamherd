#pragma once
#include <string>
#include "world.h"
inline const std::string GLSL_COMMON = "#version 420 core\n#define LANDS " + std::to_string(int(BIOMES)) + "\nconst float HALF=" + std::to_string(int(HALF_WORLD)) + "., GRIDN=" + std::to_string(GRID) + ".;" + R"(
layout(std140) uniform Frame {
  mat4 uVP, uShadow[2];
  vec4 uCam, uSun, uSunCol, uAmbSky, uAmbGnd, uZenith, uHorizon, uFog, uMisc, uSunReal, uMoon, uPlayer;
  vec4 uLP[16], uLC[16];
  vec4 uGrassA[LANDS], uGrassB[LANDS], uGround[LANDS], uRock[LANDS];
  vec4 uLook[LANDS], uFx[LANDS], uGlow[LANDS], uLit[LANDS], uCap[LANDS], uWall[LANDS], uBand[LANDS]; // layer, scale, blade, bump; cracks, petals, snow, sand; glow, bare; second colour; what grows on top of rocks
};
uniform sampler2D tHeight, tWay, tNoise, tLandW; uniform usampler2D tLandI;
#define TIME uCam.w
#define NIGHT uSunCol.w
#define saturate(x) clamp(x,0.,1.)
vec2 mapUV(vec2 xz){ return ((xz+HALF)/2.+.5)/GRIDN; }
float hash12(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
// What lies on top of rocks here, blended between the four nearest map spots.
vec4 capTint(vec2 uv){ vec2 q0=uv*GRIDN-.5, fr=fract(q0); ivec2 c0=ivec2(floor(q0)); vec4 c=vec4(0.);
  for(int k=0;k<4;k++){ ivec2 o_=ivec2(k&1,k>>1), at=clamp(c0+o_,ivec2(0),ivec2(int(GRIDN)-1)); float bw=(o_.x==1?fr.x:1.-fr.x)*(o_.y==1?fr.y:1.-fr.y); uvec4 li=texelFetch(tLandI,at,0); vec4 lw=texelFetch(tLandW,at,0); for(int e=0;e<4;e++){ if(lw[e]<=0.) break; c+=lw[e]*bw*vec4(uCap[int(li[e])].rgb,uFx[int(li[e])].z); } }
  return c; }
float terrainH(vec2 xz){ return textureLod(tHeight, mapUV(xz), 0.).r; }
// Under water: the colour of the water itself, darker with depth, with shafts of light from above.
vec3 waterCol(vec3 d){ float k=texture(tNoise,vec2(atan(d.x-uSun.x*.6,d.z-uSun.z*.6)*.9,TIME*.006)).r; vec3 c=(uSunCol.rgb*.24+uAmbSky.rgb*.85)*vec3(.055,.36,.46); c*=exp(min(uCam.y,0.)*.030)*(.55+.75*smoothstep(-.7,.9,d.y)); return c*(1.+.8*smoothstep(.48,.72,k)*smoothstep(-.05,.75,d.y)); }
)";
inline const std::string GLSL_SKY = R"(
vec3 skyBase(vec3 d){
  float h=max(d.y,0.);
  vec3 c=mix(uHorizon.rgb,uZenith.rgb,1.-exp(-h*3.6));
  float s=max(dot(d,uSunReal.xyz),0.);
  float low=1.-saturate(abs(uSunReal.y)*2.2);
  c+=uSunCol.rgb*(pow(s,6.)*.10*low+pow(s,48.)*.10)*(1.-NIGHT);
  return mix(c,uFog.rgb,exp(-h*11.)*.75);
}
)";
inline const std::string GLSL_LIGHT = GLSL_SKY + R"(
layout(binding=6) uniform sampler2DArrayShadow tShadow;
float shadowAt(vec3 P, vec3 N){
  float d=distance(P,uCam.xyz);
  if(d>150.) return 1.;
  int c=d<26.?0:1;
  vec3 q=P+N*(c==0?.05:.22);
  vec4 s=uShadow[c]*vec4(q,1.); vec3 uv=s.xyz*.5+.5;
  if(any(lessThan(uv,vec3(0.)))||any(greaterThan(uv,vec3(1.)))) return 1.;
  float px=1./2048., r=0.; float a=hash12(gl_FragCoord.xy)*6.283; mat2 R=mat2(cos(a),sin(a),-sin(a),cos(a))*px*(c==0?1.9:1.2);
  const vec2 o[5]=vec2[](vec2(0),vec2(.9,.2),vec2(-.3,.9),vec2(-.8,-.5),vec2(.4,-.9));
  for(int i=0;i<5;i++) r+=texture(tShadow,vec4(uv.xy+R*o[i],float(c),uv.z-(c==0?.0006:.0012)));
  return mix(r/5.,1.,smoothstep(120.,150.,d));
}
float cloudShadow(vec2 xz){ float n=textureLod(tNoise,xz*.0011+TIME*.0011,0.).r; return mix(1.,.42,smoothstep(.50,.72,n)*(1.-NIGHT)*uZenith.w); }
vec3 applyFog(vec3 c, vec3 P){
  if(uMisc.w>.5){ vec3 k=P-uCam.xyz; float l=length(k); return mix(waterCol(k/max(l,.001)),c,exp(-l*vec3(.062,.034,.030))); }
  vec3 v=P-uCam.xyz; float d=length(v); vec3 dir=v/max(d,.001);
  float dens=uAmbSky.w*mix(1.,.35,smoothstep(0.,60.,max(P.y,uCam.y)-14.));
  float f=1.-exp(-pow(d*dens,1.35));
  float s=pow(max(dot(dir,uSunReal.xyz),0.),7.)*(1.-NIGHT);
  return mix(c,uFog.rgb+uSunCol.rgb*s*.07,f);
}
// wrap softens the terminator, trans lets light through leaves and blades.
vec3 lit(vec3 alb, vec3 N, vec3 P, float ao, float wrap, float trans, float spec){
  float sh=shadowAt(P,N)*cloudShadow(P.xz);
  float nl=dot(N,uSun.xyz), dif=saturate((nl+wrap)/(1.+wrap)); dif*=dif*.4+.6;
  vec3 V=normalize(uCam.xyz-P);
  vec3 c=uSunCol.rgb*sh*(dif+trans*pow(saturate(dot(-V,uSun.xyz)),3.)*1.4+trans*saturate(-nl)*.35);
  c+=mix(uAmbGnd.rgb,uAmbSky.rgb,N.y*.5+.5)*ao;
  vec3 sp=vec3(0.);
  if(spec>0.){ vec3 H=normalize(V+uSun.xyz); sp+=uSunCol.rgb*sh*pow(saturate(dot(N,H)),38.)*spec*saturate(nl*4.); }
  int n=int(uMisc.x);
  for(int i=0;i<n;i++){
    vec3 L=uLP[i].xyz-P; float d2=dot(L,L), r=uLP[i].w; if(d2>r*r) continue;
    float d=sqrt(d2), a=1.-d/r; a=a*a/(1.+d2*.03); L/=max(d,.001);
    c+=uLC[i].rgb*a*(saturate((dot(N,L)+wrap+.15)/(1.15+wrap))+trans*.3);
    if(spec>0.) sp+=uLC[i].rgb*a*pow(saturate(dot(N,normalize(V+L))),30.)*spec;
  }
  if(uMisc.w>.5&&P.y<0.){ float k1=texture(tNoise,P.xz*.09+TIME*.016).r, k2=texture(tNoise,P.xz*.11-TIME*.013).r; c*=.75+1.6*pow(saturate(1.-abs(k1-k2)*2.6),10.)*saturate(N.y+.2)*(1.-NIGHT*.8)*exp(P.y*.05); }
  return alb*c+sp;
}
)";
inline const std::string VS_TERRAIN = GLSL_COMMON + R"(
layout(location=0) in vec3 aP; // xz in 0..1, y = skirt depth
uniform vec3 uChunk; // origin xz, size
out vec3 vP;
void main(){ vec2 xz=uChunk.xy+aP.xz*uChunk.z; vP=vec3(xz.x,terrainH(xz)-aP.y,xz.y); gl_Position=uVP*vec4(vP,1.); }
)";
inline const std::string FS_TERRAIN = GLSL_COMMON + GLSL_LIGHT + R"(
layout(binding=4) uniform sampler2DArray tGround;
in vec3 vP; out vec4 o;
vec3 bump(vec2 g,vec3 N,float k){ return normalize(N+vec3(g.x,0.,g.y)*k); }
void main(){
  vec2 uv=mapUV(vP.xz); const float e=1./GRIDN;
  float hx=texture(tHeight,uv-vec2(e,0)).r-texture(tHeight,uv+vec2(e,0)).r, hz=texture(tHeight,uv-vec2(0,e)).r-texture(tHeight,uv+vec2(0,e)).r;
  vec3 N=normalize(vec3(hx,4.,hz)), N0=N;
  vec2 B=texture(tWay,uv).rg; // road, no grass
  // The four map spots around this point name their lands. Mostly that is one land, so gather each only once.
  int id[8]; float w[8]; int n=0; vec2 q0=uv*GRIDN-.5, fr=fract(q0); ivec2 c0=ivec2(floor(q0));
  uvec4 one=textureGather(tLandI,uv,0); vec4 full=textureGather(tLandW,uv,0);
  if(all(equal(one,one.xxxx))&&all(greaterThan(full,vec4(.998)))) id[0]=int(one.x), w[0]=1., n=1; // deep inside one land, which is nearly everywhere
  else for(int k=0;k<4;k++){ ivec2 o_=ivec2(k&1,k>>1), at=clamp(c0+o_,ivec2(0),ivec2(int(GRIDN)-1)); float bw=(o_.x==1?fr.x:1.-fr.x)*(o_.y==1?fr.y:1.-fr.y); uvec4 li=texelFetch(tLandI,at,0); vec4 lw=texelFetch(tLandW,at,0);
    for(int e=0;e<4;e++){ if(lw[e]<=0.) break; int j=0; while(j<n&&id[j]!=int(li[e])) j++; if(j==n){ if(n==8) continue; id[n]=int(li[e]); w[n]=0.; n++; } w[j]+=lw[e]*bw; } }
  vec2 dx=dFdx(vP.xz), dy=dFdy(vP.xz);
  float macro=texture(tNoise,vP.xz*.013).r, mid=texture(tNoise,vP.xz*.07).g;
  vec3 alb=vec3(0.), em=vec3(0.), rock=vec3(0.), dirt=vec3(0.); vec2 g=vec2(0.); float ws=0., H=0., sand=0., bare=0., crk=0., snow=0.; vec3 hot=vec3(0.), sno=vec3(0.);
  for(int j=0;j<n;j++){ int i=id[j]; float wi=w[j]; vec4 L=uLook[i], X=uFx[i]; sand+=wi*X.w; bare+=wi*uGlow[i].w; crk+=wi*X.x; hot+=wi*X.x*uGlow[i].rgb; snow+=wi*X.z; sno+=wi*X.z*uGround[i].rgb; if(wi<.04) continue;
    vec4 t=textureGrad(tGround,vec3(vP.xz*L.y,L.x),dx*L.y,dy*L.y);
    vec3 under=mix(uGrassA[i].rgb*1.3,uGrassB[i].rgb*.62,t.r); float gr=uGrassA[i].w;
    vec3 c=mix(uGround[i].rgb*(.62+t.r*.62),under,gr*.8*(1.-B.r)*step(.3,gr));
    c*=.72+t.a*.35+macro*.35;
    if(X.x>0.){ float crack=smoothstep(.16,.02,t.r); em+=wi*X.x*uGlow[i].rgb*crack*smoothstep(.52,.70,macro+mid*.25)*(.75+.25*sin(TIME*1.3+vP.x*.3))*(1.-B.r); }
    if(X.y>0.) c=mix(c,mix(uGlow[i].rgb,uLit[i].rgb,fract(t.a*7.)),step(.80,t.a)*(1.-B.r)*.9*X.y); // fallen petals
    if(X.z>0.){ float gl=step(.985,hash12(floor(vP.xz*26.)))*smoothstep(26.,6.,distance(vP,uCam.xyz)); em+=wi*X.z*uSunCol.rgb*gl*.55*pow(saturate(.5+.5*sin(dot(vP-uCam.xyz,vec3(9.,5.,7.)))),6.); c=mix(c,vec3(.44,.55,.74)*.8,smoothstep(.5,.2,t.r)*.45); } // snow crystals, blue in the hollows
    alb+=c*wi; g+=(t.gb*2.-1.)*wi*L.w; rock+=uRock[i].rgb*wi; dirt+=mix(uGround[i].rgb,vec3(dot(uGround[i].rgb,vec3(.33))),.25)*wi; H+=t.r*wi; ws+=wi;
  }
  alb/=ws; g/=ws; rock/=ws; dirt/=ws;
  if(B.r>.01){ vec4 t=texture(tGround,vec3(vP.xz*.17,1.)); float m=smoothstep(.25,.65,B.r+(t.r-.4)*.35);
    dirt=mix(dirt,vec3(.150,.098,.060)*(dot(dirt,vec3(.4))/.085*.5+.5),.55); vec3 c=mix(dirt*.95,dirt*.75+vec3(.060,.055,.052),smoothstep(.42,.6,t.r)); c*=.66+t.a*.45+t.r*.25;
    alb=mix(alb,c,m); g=mix(g,(t.gb*2.-1.)*1.0,m); em*=1.-m; }
  N=bump(g,N,1.);
  float st=smoothstep(.86,.72,N0.y+(mid-.5)*.12); st*=1.-smoothstep(.5,.9,sand)*.7*smoothstep(.52,.74,N0.y); // sand lies on slopes, not on walls
  vec3 PX=dFdx(vP), PY=dFdy(vP); if(st>.01){ int top=id[0]; float tw=w[0]; for(int j=1;j<n;j++) if(w[j]>tw) tw=w[j],top=id[j]; vec4 W=uWall[top], BA=uBand[top];
    float k=smoothstep(.3,.7,abs(N0.x)/(abs(N0.x)+abs(N0.z)+.001)); // only the side that shows is read, and the fine grain only up close
    #define WALL(s_,o_,l_) (k<.01?textureGrad(tGround,vec3(vP.xy*(s_)+(o_),l_),PX.xy*(s_),PY.xy*(s_)):k>.99?textureGrad(tGround,vec3(vP.zy*(s_)+(o_),l_),PX.zy*(s_),PY.zy*(s_)):mix(textureGrad(tGround,vec3(vP.xy*(s_)+(o_),l_),PX.xy*(s_),PY.xy*(s_)),textureGrad(tGround,vec3(vP.zy*(s_)+(o_),l_),PX.zy*(s_),PY.zy*(s_)),k))
    vec4 t=WALL(W.y,0.,W.x);
    // Rock at three sizes: great blocks, the cracks between, and grain up close. Then stains where water ran down, light worn edges and dust on the ledges.
    float comb=step(9.5,W.x)*step(W.x,10.5), dist=distance(vP,uCam.xyz), near_=smoothstep(60.,14.,dist);
    vec4 tb=WALL(W.y*.23,.37,3.), tf=vec4(.5); if(near_>0.) tf=WALL(.62,0.,4.);
    tb=mix(tb,vec4(.62,.5,.5,tb.a),comb*.9); vec2 nn=(t.gb*2.-1.)*.95+(tb.gb*2.-1.)*1.15+(tf.gb*2.-1.)*.75*near_; float hh=.44*t.r+.38*tb.r+.18*mix(.5,tf.r,near_);
    vec3 RN=normalize(N0+mix(vec3(nn.x,nn.y,0.),vec3(0.,nn.y,nn.x),k));
    float bs=fract(vP.y/W.z+(mid-.5)*.5+macro*.6); vec3 rk=mix(rock,BA.rgb,BA.w*smoothstep(.42,.50,bs)*smoothstep(1.,.92,bs)); float along=k>.5?vP.z:vP.x, run=texture(tNoise,vec2(along*.085,vP.y*.011)).r, run2=texture(tNoise,vec2(along*.31+.4,vP.y*.024)).g;
    vec3 rc=rk*(.20+hh*1.45)*(.74+t.a*.26+tb.a*.26); rc*=mix(vec3(.90,.95,1.08),vec3(1.12,1.01,.86),tb.a); rc*=mix(1.,.62,smoothstep(.52,.74,run)*.8+smoothstep(.60,.80,run2)*.35);
    rc+=rk*.42*smoothstep(.50,.66,hh)*smoothstep(-.05,.55,RN.y); rc*=mix(.34,1.,smoothstep(.02,.24,tb.r))*mix(.55,1.,smoothstep(.0,.20,t.r)); rc=mix(rc,alb*(.7+.5*tf.r),smoothstep(.34,.62,RN.y+(tb.a-.5)*.25)*smoothstep(.30,.52,hh)*.80); if(W.x>14.5) rc=mix(rc,.5+.5*cos(6.283*(t.a*9.+vec3(0.,.33,.67))),step(.80,t.a)*.8); if(crk>.5) em+=hot/crk*.93*smoothstep(.12,.02,t.r)*st*smoothstep(.45,.6,macro);
    rc=mix(rc,alb,smoothstep(.55,.95,RN.y)*.5); if(snow>0.) rc=mix(rc,sno/snow*1.05,snow*smoothstep(.42,.72,RN.y)*.85);
    alb=mix(alb,rc,st); N=normalize(mix(N,RN,st)); }
  float wet=smoothstep(.9,.0,vP.y)*step(vP.y,3.); alb*=mix(1.,.55,wet);
  float ao=mix(.62,1.,saturate(H*1.4))*mix(1.,.72,(1.-B.g)*(1.-bare)*(1.-st));
  vec3 c=lit(alb,N,vP,ao,.05,0.,wet*.12)+em;
  if(vP.y<.0&&uMisc.w<.5){ float k1=texture(tNoise,vP.xz*.09+TIME*.016).r, k2=texture(tNoise,vP.xz*.11-TIME*.013).r; c+=alb*uSunCol.rgb*pow(saturate(1.-abs(k1-k2)*2.6),14.)*1.1*smoothstep(0.,-.4,vP.y)*(1.-NIGHT*.8); }
  if(vP.y<0.) c*=uMisc.w>.5?exp(vP.y*vec3(.034,.014,.010)):exp(vP.y*vec3(.55,.30,.24));
  o=vec4(applyFog(c,vP),1.);
}
)";
inline const std::string VS_GRASS = GLSL_COMMON + R"(
layout(location=0) in vec4 aA; // xz in tile, side, t
layout(location=1) in vec4 aR;
uniform vec4 uTile; // origin xz, fade distance, near distance
out vec3 vP, vN; out vec4 vC;
void main(){
  vec2 xz=uTile.xy+aA.xy; vec2 uv=mapUV(xz);
  float bare=textureLod(tWay,uv,0.).g; float den=0., hh=0.; vec3 ca=vec3(0.), cb=vec3(0.);
  vec2 q0=uv*GRIDN-.5, fr=fract(q0); ivec2 c0=ivec2(floor(q0));
  uvec4 one=textureGather(tLandI,uv,0); vec4 full=textureGather(tLandW,uv,0);
  if(all(equal(one,one.xxxx))&&all(greaterThan(full,vec4(.998)))){ int i=int(one.x); den=uGrassA[i].w; hh=uLook[i].z; ca=uGrassA[i].rgb; cb=uGrassB[i].rgb; }
  else for(int k=0;k<4;k++){ ivec2 o_=ivec2(k&1,k>>1), at=clamp(c0+o_,ivec2(0),ivec2(int(GRIDN)-1)); float bw=(o_.x==1?fr.x:1.-fr.x)*(o_.y==1?fr.y:1.-fr.y); uvec4 li=texelFetch(tLandI,at,0); vec4 lw=texelFetch(tLandW,at,0);
    for(int e=0;e<4;e++){ if(lw[e]<=0.) break; int i=int(li[e]); float wi=lw[e]*bw; den+=wi*uGrassA[i].w; hh+=wi*uLook[i].z; ca+=wi*uGrassA[i].rgb; cb+=wi*uGrassB[i].rgb; } }
  float y=terrainH(xz); float n=textureLod(tNoise,xz*.021,0.).r, n2=textureLod(tNoise,xz*.006,0.).g;
  float e=1.6; vec3 G=normalize(vec3(terrainH(xz-vec2(e,0))-terrainH(xz+vec2(e,0)),2.*e,terrainH(xz-vec2(0,e))-terrainH(xz+vec2(0,e))));
  float dist=distance(xz,uCam.xz), keep=den*(1.-bare)*smoothstep(.76,.86,G.y)*smoothstep(.5,1.0,y);
  float H=hh*(.55+aR.x*.75)*(.55+n*.95)*(1.-smoothstep(uTile.z*.72,uTile.z,dist+aR.y*6.));
  if(aR.z>keep) H=0.;
  float t=aA.w, a=aR.w*6.283, wdt=(.030+.022*aR.y)*(1.+dist*.035);
  vec2 dir=vec2(cos(a),sin(a)); vec3 side=vec3(-dir.y,0.,dir.x);
  float gust=textureLod(tNoise,xz*.018+vec2(TIME*.045,TIME*.02),0.).r;
  vec2 wind=vec2(.8,.45)*((gust-.38)*1.7*uAmbGnd.w+.05*sin(TIME*2.3+aR.x*30.));
  vec2 lean=dir*(.18+.32*aR.y)+wind;
  vec2 pd=xz-uPlayer.xz; float pl=length(pd); lean+=pd/max(pl,.05)*smoothstep(1.3,.2,pl)*1.3*step(abs(y-uPlayer.y),2.);
  float L=length(lean); lean*=min(1.,1.25/max(L,.001));
  vec3 P=vec3(xz.x,y-.02,xz.y)+side*aA.z*wdt*(1.-t*t)*step(.001,H); P.xz+=lean*t*t*H; P.y+=H*t*(1.-.28*dot(lean,lean)*t);
  vP=P; vN=normalize(mix(G,normalize(vec3(-lean.x*t,1.,-lean.y*t)+side*aA.z*.6),.55));
  vec3 tip=cb*(.70+.55*n2+.35*(aR.x-.5)); tip=mix(tip,tip*vec3(1.25,1.02,.62),smoothstep(.55,.8,n)*.6);
  vC=vec4(mix(ca,tip,t*t*.45+t*.55),mix(.32,1.,t));
  gl_Position=uVP*vec4(P,1.); if(H<=0.) gl_Position=vec4(0,0,-2,1);
}
)";
inline const std::string FS_GRASS = GLSL_COMMON + GLSL_LIGHT + R"(
in vec3 vP,vN; in vec4 vC; out vec4 o;
void main(){ vec3 c=lit(vC.rgb,normalize(vN),vP,vC.a,.35,.38*vC.a,0.); float gs=texture(tNoise,vP.xz*.018+vec2(TIME*.045,TIME*.02)).r; vec3 V=normalize(uCam.xyz-vP); c+=uSunCol.rgb*vC.rgb*vC.a*vC.a*smoothstep(.45,.75,gs)*(.35+.9*pow(saturate(dot(-V,uSun.xyz)),4.)); o=vec4(applyFog(c,vP),1.); }
)";
inline const std::string VS_OBJ = GLSL_COMMON + R"(
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; layout(location=3) in vec2 aUV; layout(location=4) in vec4 aM;
layout(location=5) in vec4 iA; layout(location=6) in vec4 iB; layout(location=7) in vec4 iC;
uniform mat4 uModel; uniform float uUseModel; uniform float uFade; uniform mat4 uProj; uniform float uDepth;
invariant gl_Position; // the leaf passes must land on exactly the same depth
out vec3 vP,vN,vL; out vec4 vC; out vec2 vUV; flat out ivec2 vMat; out float vAO; flat out vec4 vX; flat out vec3 vTint;
float gooey(vec3 q){ return .42*sin(q.x*5.3+TIME*6.1+q.y*2.)+.38*sin(q.y*6.7-TIME*7.7+q.z*3.1)+.34*sin(q.z*5.9+TIME*5.3+q.x*2.3); }
void main(){
  int mat=int(aM.x*255.+.5); vec3 lp=aP, ln=aN;
  if(mat==13){ // goo: push the surface in and out, then rebuild the normal from the slope
    vec3 t1=normalize(cross(ln,abs(ln.y)>.9?vec3(1.,0.,0.):vec3(0.,1.,0.))), t2=cross(ln,t1); float g=gooey(aP), e=.03, amp=iC.w*smoothstep(-.02,.18,aP.y+(aUV.x>.99&&aUV.x<1.01?1.:0.)); lp+=ln*g*amp; ln=normalize(ln-amp*(t1*(gooey(aP+t1*e)-g)+t2*(gooey(aP+t2*e)-g))/e); }
  vec3 p=lp*iB.xyz, n=ln/max(iB.xyz,vec3(.001));
  float c=cos(iA.w), s=sin(iA.w); mat3 R=mat3(c,0,-s, 0,1,0, s,0,c);
  if(iB.w<-.5){ float k=-iB.w-1., a=(floor(k)/4095.-.5)*3.14159265, b=(fract(k)-.5)*6.2831853, ca=cos(a), sa=sin(a), cb=cos(b), sb=sin(b); R=R*mat3(1,0,0, 0,ca,sa, 0,-sa,ca)*mat3(cb,sb,0, -sb,cb,0, 0,0,1); } // a joint: tilt and roll
  p=R*p; n=normalize(R*n); vec3 w=p+iA.xyz;
  if(uUseModel>.5){ w=(uModel*vec4(p,1.)).xyz; n=normalize(mat3(uModel)*n); }
  else {
    float f=1.-smoothstep(uFade*.82,uFade,distance(iA.xyz,uCam.xyz)); w=iA.xyz+p*f;
    if(aM.y>0.){ float g=textureLod(tNoise,iA.xz*.018+vec2(TIME*.045,TIME*.02),0.).r; float ph=TIME*1.7+iB.w*20.+aP.y*.6+aP.x;
      vec3 sw=vec3(.8,0.,.45)*(g-.35)*1.1+vec3(sin(ph),.5*sin(ph*1.7),cos(ph*.8))*.10; w+=sw*aM.y*uAmbGnd.w*min(iB.x,1.6)*f; }
  }
  vP=w; vN=n; vL=aP; vC=aC; vUV=aUV; vMat=ivec2(mat,int(aM.w*255.+.5)); vAO=aM.z; vX=vec4(iC.w,iB.w<-.5?.4:iB.w,iB.x,iA.y); vTint=iC.rgb;
  gl_Position=(uUseModel>.5&&uDepth<.5?uProj:uVP)*vec4(w,1.);
}
)";
inline const std::string VS_OBJ_SHADOW = [] { std::string s = VS_OBJ; size_t p = s.find("gl_Position=(uUse"); return s.substr(0, p) + "gl_Position=uProj*vec4(w,1.);\n}\n"; }();
inline const std::string FS_OBJ_SHADOW = R"(#version 420 core
in vec2 vUV; flat in ivec2 vMat; layout(binding=5) uniform sampler2D tLeaf;
void main(){ if(vMat.x==2&&texture(tLeaf,vUV).a<.4) discard; if(vMat.x==11) discard; }
)";
inline const std::string FS_LEAF_DEPTH = R"(#version 420 core
in vec2 vUV; layout(binding=5) uniform sampler2D tLeaf;
void main(){ if(texture(tLeaf,vUV).a<.42) discard; }
)";
inline const std::string FS_OBJ = GLSL_COMMON + GLSL_LIGHT + R"(
layout(binding=4) uniform sampler2DArray tGround; layout(binding=5) uniform sampler2D tLeaf;
in vec3 vP,vN,vL; in vec4 vC; in vec2 vUV; flat in ivec2 vMat; in float vAO; flat in vec4 vX; flat in vec3 vTint;
uniform float uIcon, uUseModel, uAlpha, uDepth; out vec4 o;
vec3 triN(vec4 a,vec4 b,vec4 c,vec3 w,vec3 N,float k){ return normalize(N+(vec3(0.,a.b*2.-1.,a.g*2.-1.)*w.x+vec3(b.g*2.-1.,0.,b.b*2.-1.)*w.y+vec3(c.g*2.-1.,c.b*2.-1.,0.)*w.z)*k); }
// Cute face: returns rgb with coverage in a. q is centred between the eyes.
vec4 face(vec2 q,float mood,float blink,vec3 body){
  vec4 r=vec4(0.); float sx=abs(q.x); float aa=fwidth(q.y)*1.2+.002;
  vec2 bl=(vec2(sx,q.y)-vec2(.345,-.115))/vec2(.085,.05); r=vec4(.80,.22,.24,.34*smoothstep(1.,.2,length(bl)));
  vec2 c=vec2(.205,.0);
  if(mood>.5&&mood<1.5){ vec2 e=(vec2(sx,q.y)-c+vec2(0.,.055))/vec2(.085,.10); float d=abs(length(e)-1.)*.085; float a=smoothstep(.019+aa,.019-aa,d)*smoothstep(0.,.2,e.y); r=mix(r,vec4(.030,.018,.035,1.),a); }
  else { float ry=.118*max(1.-blink,.10); vec2 e=(vec2(sx,q.y)-c)/vec2(.080,ry); float d=length(e); float a=smoothstep(1.+aa*9.,1.-aa*3.,d);
    vec3 ec=mix(vec3(.018,.012,.024),body*.55+vec3(.03),smoothstep(.15,-.95,e.y)*.8);
    vec2 h=vec2(q.x>0.?e.x:-e.x,e.y); if(blink<.6){ ec=mix(ec,vec3(.92),smoothstep(.36,.26,length((h-vec2(-.24,.40))*vec2(1.,.92)))); ec=mix(ec,vec3(.60),smoothstep(.17,.11,length(h-vec2(.34,-.42)))); }
    r=mix(r,vec4(ec,1.),a); }
  float k=mood>1.5?-1.:1.; float mw=mood>1.5?.045:.062; float my=-.105+(mood>1.5?-.012:0.)+k*(q.x*q.x*7.5-.012); float md=abs(q.y-my)/sqrt(1.+225.*q.x*q.x);
  if(mood>.5&&mood<1.5){ vec2 m=(q-vec2(0.,-.095))/vec2(.060,.058); float a=smoothstep(1.05,.92,length(m))*smoothstep(.12,-.02,m.y); r=mix(r,vec4(mix(vec3(.10,.02,.03),vec3(.60,.16,.18),smoothstep(-.2,-.7,m.y)),1.),a); }
  else r=mix(r,vec4(.035,.02,.035,1.),smoothstep(.0115+aa,.0115-aa,md)*smoothstep(mw+.006,mw-.006,abs(q.x)));
  return r;
}
vec4 evil(vec2 q,float big,out vec3 em){
  float sx=abs(q.x); vec2 e=vec2(sx-.215,q.y); float cut=e.y-(e.x*.55+.035); float d=length(e/vec2(.115,.095)); float a=smoothstep(1.05,.92,d)*smoothstep(.012,-.012,cut);
  em=mix(vec3(2.2,.42,.10),vec3(3.2,1.7,.6),smoothstep(.6,.1,length((e-vec2(-.01,-.02))/vec2(.05,.08))))*a; float r=a;
  float zig=abs(fract(q.x*9.)-.5)*.075; float m=smoothstep(.012,.0,abs(q.y+.155-q.x*q.x*.6-zig*big)-.030*big-.004)*smoothstep(.215,.195,sx); r=max(r,m); em+=vec3(1.1,.20,.05)*m*.55*big;
  return vec4(vec3(.01),r);
}
float gyr(vec3 q){ return dot(sin(q),cos(q.yzx)); }
vec3 bumped(vec3 N,vec3 P,float h){ vec3 dx=dFdx(P),dy=dFdy(P),a=cross(dy,N),b=cross(N,dx); float d=dot(dx,a); vec3 g=(dFdx(h)*a+dFdy(h)*b)*sign(d); return normalize(max(abs(d),1e-12)*N-g); }
const vec3 FIN[9]=vec3[9](vec3(1.),vec3(.46,.165,.07),vec3(.50,.32,.075),vec3(.27,.31,.37),vec3(.72,.42,.06),vec3(.025,.27,.15),vec3(.02,.07,.44),vec3(.24,.04,.46),vec3(.52,.50,.58));
// The surface of an upgraded part. t is the finish, q the place on it, own its colour before any upgrade. Gives a colour, a bent normal and how much it mirrors.
vec3 finish(float t,vec3 q,vec3 P,vec3 own,vec3 V,inout vec3 N,out float mir,out vec3 glow){
  int k=int(t+.5); float px=length(fwidth(q)), fine=1.-smoothstep(.35,1.3,px), n=texture(tNoise,q.xy*.11+q.z*.09).g; vec3 c=k>0?FIN[min(k,8)]:own; mir=.55; glow=vec3(0.); float h=0.;
  if(k==0){ c*=.70+n*.45; mir=.38; }
  else if(k==1){ float g=gyr(q*2.7)*.6+gyr(q*4.3+2.)*.4; h=g*.030; c*=.78+.30*n+.12*g*fine; } // hammered copper
  else if(k==2){ float s=abs(fract((q.y+q.z)*.55)-.5)*2.; float l=smoothstep(.80,.92,s); float r=smoothstep(.10,.03,abs(s-.35)); h=-.05*l-.03*r; c*=mix(1.,.35,max(l,r*.7)*fine)*(.85+.25*n); } // engraved brass
  else if(k==3){ float br=texture(tNoise,vec2(q.x*.02+q.y*.35,q.z*.02+q.y*.21)).r; vec2 d=vec2(q.x+q.y+q.z,q.y-q.z+q.x*.3)*1.9; float s=smoothstep(.45,.75,sin(d.x)*sin(d.y)); h=.055*s; c*=.62+.55*br+.25*s*fine; mir=.75; } // steel plate
  else if(k==4){ float l=smoothstep(.26,.10,abs(gyr(q*1.7))); h=.05*l; c=mix(c*.52,c*1.12,mix(.65,l,fine)); mir=.72; } // gold with scrolls
  else if(k==5){ float w=texture(tNoise,q.xy*.06+q.z*.05).r*3.; float l=smoothstep(.13,.04,abs(gyr(q*.95+w))); c=mix(c*(.55+.75*n),FIN[4],l*fine); mir=.50; glow=vec3(.003,.03,.015)*(1.-l); } // jade with veins of gold
  else if(k==6){ vec2 d=vec2(q.x+q.y+q.z,q.y-q.z+q.x*.3)*.62; vec2 f=abs(fract(d)-.5); float l=smoothstep(.41,.46,max(f.x,f.y)); h=.10*(.5-max(f.x,f.y)); c=mix(c*(1.5-1.6*max(f.x,f.y)),vec3(.36,.40,.48),l*fine); glow=vec3(.003,.018,.10)*(1.-l); mir=.70; } // sapphire set in silver
  else if(k==7){ float g=abs(sin(q.x*1.7+q.y*1.1))+abs(sin(q.y*1.5-q.z*1.3))+abs(sin(q.z*1.6+q.x*.7)); h=.09*g; vec3 e=floor(q*2.4); float s=hash12(e.xy+e.z*17.); vec3 f=fract(q*2.4)-.5; float st=step(.86,s)*smoothstep(.30,.0,length(f))*(.5+.5*sin(TIME*2.6+s*90.)); c*=.55+.35*g; glow=vec3(.03,.004,.07)+vec3(1.1,.8,1.3)*st*fine; mir=.60; } // amethyst with stars in it
  else { float ph=gyr(q*.55)*.55+dot(N,V)*1.1+TIME*.10; vec3 r=.5+.5*cos(6.283*(ph+vec3(0.,.33,.67))); float l=smoothstep(.20,.07,abs(gyr(q*1.35+4.))); h=.04*l; c=mix(mix(vec3(.60,.56,.62),r,.66)*mix(vec3(.62),r,.55)*.80,FIN[4],l*fine); glow=r*r*r*.07*(1.-l); mir=.55; } // opal in gold
  N=bumped(N,P,h*fine); return c;
}
vec3 mirrored(vec3 N,vec3 V){ vec3 R=reflect(-V,N); if(uIcon>.5) return mix(vec3(.10,.08,.09),vec3(.95,.97,1.),smoothstep(-.25,.45,R.y))+vec3(1.3)*smoothstep(.86,.97,dot(R,normalize(vec3(-.45,.75,.5)))); float e=smoothstep(-.20,.38,R.y); return mix(uAmbGnd.rgb*.45,uAmbSky.rgb*1.05,e)+uSunCol.rgb*.04*e+(uSunCol.rgb*.22+uAmbSky.rgb*1.2)*smoothstep(.84,.97,dot(R,normalize(vec3(-.45,.75,.45)))); }
void main(){
  int m=vMat.x; float ex=vMat.y>0?1.:0.; vec3 N=normalize(vN), alb=vC.rgb*vTint, em=vec3(0.); float ao=vAO, wrap=.12, tr=0., sp=0.;
  vec3 V=normalize(uCam.xyz-vP); if(uUseModel>.5&&uDepth<.5) V=normalize(-vP); if(uIcon>.5) V=vec3(0,0,1);
  if(m!=2&&m!=0&&dot(N,V)<-.35&&m!=5) N=-N;
  float ndv=saturate(dot(N,V)); vec3 VR=uUseModel>.5?vP:vP-uCam.xyz;
  if(m==0){ if(dot(N,V)<0.&&ex>.5) N=normalize(N-2.*dot(N,V)*V*.5); tr=ex*.28; wrap=.25; float n=texture(tNoise,vL.xy*.9+vL.z*.7).g; alb*=.82+n*.36; }
  else if(m==1){ vec4 t=texture(tGround,vec3(vUV.x*2.,vUV.y*.5,6.)); alb*=.45+t.r*.95; vec3 T=normalize(cross(vec3(0,1,0),N)+1e-4); N=normalize(N+T*(t.g*2.-1.)*.9+vec3(0,1,0)*(t.b*2.-1.)*.35); float ms=smoothstep(.45,.75,N.y+texture(tNoise,vP.xz*.2+vP.y*.1).r*.35-.1); alb=mix(alb,uGrassB[0].rgb*.5,ms*.35*(1.-uIcon)*step(vX.z,50.)*uGrassA[0].w*0.); }
  else if(m==2){ vec4 t=texture(tLeaf,vUV); if(t.a<.42) discard; float hv=fract(vX.y*7.3); alb=vC.rgb*vTint*(.45+t.r*.85)*(.86+hv*.28); alb=mix(alb*vec3(.72,.80,.95),alb*vec3(1.12,1.06,.86),vAO); ao=vAO*(.45+t.g*.55); wrap=.45; tr=.34; }
  else if(m==3){ vec3 q=vP*(ex>.5?.085:.24); if(uUseModel>.5||uIcon>.5) q=vL; vec3 w=pow(abs(N),vec3(4.)); w/=w.x+w.y+w.z; vec4 a=texture(tGround,vec3(q.zy,3.)),b=texture(tGround,vec3(q.xz,3.)),c=texture(tGround,vec3(q.xy,3.)); vec4 t=a*w.x+b*w.y+c*w.z; vec3 N1=N; N=triN(a,b,c,w,N,.95); float gr=1.; if(uUseModel<.5&&uIcon<.5){ vec3 f=vP*.83; float nr=smoothstep(42.,8.,distance(vP,uCam.xyz)); vec4 big=texture(tGround,vec3((w.x>w.z?vP.zy:vP.xy)*(ex>.5?.031:.075)+.3,4.)); if(nr>.01){ vec4 a2=texture(tGround,vec3(f.zy,4.)),b2=texture(tGround,vec3(f.xz,4.)),c2=texture(tGround,vec3(f.xy,4.)); vec4 t2=a2*w.x+b2*w.y+c2*w.z; N=triN(a2,b2,c2,w,N,.55*nr); gr=mix(1.,.62+t2.r*.95,nr); } gr*=(.66+big.r*.72)*mix(1.,.72,smoothstep(.54,.76,texture(tNoise,vec2((w.x>w.z?vP.z:vP.x)*.10,vP.y*.015)).r)*(1.-w.y)); alb*=mix(vec3(.92,.96,1.06),vec3(1.10,1.01,.88),big.a); }
    alb*=(.30+t.r*.90)*(.78+t.a*.36)*gr; float ms=smoothstep(.55,.95,N1.y+(t.r-.5)*.5); vec2 uv=mapUV(vP.xz); vec4 gc=capTint(uv); if(uUseModel<.5&&uIcon<.5) alb=mix(alb,gc.rgb*(.5+t.r*.4),ms*mix(.75,1.,gc.a)); }
  else if(m==4){ float pulse=.88+.12*sin(TIME*1.6+vX.y*30.+vL.x); float k=vC.a; vec3 g=vC.rgb*vTint; float warm=step(.95,vC.r)*step(vC.b,.35); em=g*g*k*(warm>.5&&uIcon<.5?mix(.35,3.0,NIGHT):2.2)*pulse; alb=g*.40; ao=1.; }
  else if(m==5){ float f=pow(1.-ndv,2.2); float band=.5+.5*sin(vL.y*7.+dot(N,vec3(4,2,3))*3.); vec3 g=vC.rgb*vTint; alb=g*(.34+.40*band); em=g*(vC.a*(.36+f*1.5)+.07*band)*(uIcon>.5?.9:1.); { float tw=pow(.5+.5*sin(TIME*2.3+vX.y*40.+vL.y*5.),14.); em+=vec3(.9,.9,1.)*tw*pow(ndv,8.)*.35*(1.-uIcon); } sp=.55; }
  else if(m==6||m==10){ // skin (6) or body with a face (10)
    float up=saturate(vL.y); vec3 base=vC.rgb; if(ex>.5&&m==10) base*=vTint; else if(m==10) base*=vTint;
    float mottled=texture(tNoise,vL.xy*.55+vL.z*.4+vX.y).g; base*=.86+mottled*.26; base=mix(base*base*.55+base*.12,base*1.02,smoothstep(0.,.95,up));
    if(m==10){ vec2 q=vec2(vUV.x*3.14159*.6,vL.y-.44); float mood=floor(vX.x/2.), blink=vX.x-mood*2.;
      if(abs(vUV.x)<.42){ if(ex>.5){ vec3 e2; vec4 f=evil(q,mood>.5?1.:0.,e2); base=mix(base,f.rgb,f.a); em+=e2; }
        else { vec4 f=face(q,mood,blink,base); base=mix(base,f.rgb,f.a); if(f.a>.95&&f.r>.85) em+=vec3(.12); } }
      if(ex>.5&&mood<.5){ em+=vTint*.35*pow(1.-ndv,2.); } }
    alb=base; em+=base*(pow(1.-ndv,2.5)*.08+.02)*(1.-NIGHT*.4); wrap=.42; tr=.12; sp=.0; { vec3 H=normalize(V+uSun.xyz); float g=pow(saturate(dot(N,H)),70.)*.55+pow(saturate(dot(N,normalize(V+vec3(0,1.1,0)))),26.)*.14; em+=(uSunCol.rgb*.5+uAmbSky.rgb*.8)*g*(1.-uIcon); } if(vX.x<0.) em+=vec3(.22,.10,.06); }
  else if(m==13){ // two colours stirred together: the tint, and a second one packed into the seed
    float k=vX.y; vec3 two=vec3(floor(k/4096.),floor(mod(k,4096.)/64.),mod(k,64.))/63.; vec3 q=vL*1.3; float a=atan(q.x,q.z)+q.y*3.2+TIME*1.6; float sw=.5+.5*sin(a*2.+2.4*texture(tNoise,q.xy*.22+TIME*.06).r*3.+TIME*.8);
    vec3 base=mix(vTint,two,smoothstep(.34,.66,sw)); base=mix(base*base*.55+base*.16,base*1.05,smoothstep(0.,.9,saturate(vL.y+(vUV.x>.99?.5:0.))));
    if(abs(vUV.x)<.42){ vec4 f=face(vec2(vUV.x*3.14159*.6,vL.y-.47),1.,0.,base); base=mix(base,f.rgb,f.a); }
    alb=base; em+=base*(pow(1.-ndv,2.)*.42+.06); wrap=.45; tr=.30; vec3 H=normalize(V+uSun.xyz); float g=pow(saturate(dot(N,H)),90.)*.9+pow(saturate(dot(N,normalize(V+vec3(0,1.1,0)))),34.)*.35; em+=(uSunCol.rgb*.5+uAmbSky.rgb*.9)*g; }
  else if(m==7){ sp=.80; float n=texture(tNoise,vL.xy*1.7+vL.z).g; alb*=.62+n*.5; em+=alb*pow(1.-ndv,3.)*.25*uAmbSky.rgb; }
  else if(m==8){ vec2 uv=abs(N.y)>.7?vL.xz:vec2(abs(N.x)>.7?vL.z:vL.x,vL.y); vec4 t=texture(tGround,vec3(uv.yx*.42,7.)); alb*=.48+t.r*.80; N=normalize(N+vec3(t.g*2.-1.,0.,t.b*2.-1.)*.35); }
  else if(m==9){ wrap=.3; sp=.28; alb*=.82+.35*saturate(vL.y*2.+.5); if(ex>.5) em+=alb*.15; em+=alb*pow(1.-ndv,3.)*.18; }
  else if(m==12){ float s=fract(vUV.y+vUV.x); float r=smoothstep(.40,.46,s)*smoothstep(1.,.94,s); float g=.5+.5*sin(vUV.x*6.283*26.); alb=mix(vC.rgb,vec3(.42,.105,.10),r)*vTint*(.74+.26*g); N=normalize(N+cross(N,vec3(.3,.2,1.))*(g-.5)*.22); sp=.05; 
#ifndef PLAIN
if(vC.a>.5){ float mr; vec3 gl, N0=N, c1=finish(max(vX.x,0.),vL*22.,VR*22.,vec3(.42,.105,.10),V,N,mr,gl); if(vX.x>.5){ alb=mix(vC.rgb*(.80+.20*g),c1*(.72+.28*g),r); em+=r*(c1*mirrored(N,V)*mr+gl); } else { alb=mix(vC.rgb,c1,r)*(.76+.24*g); em+=mix(.10,.16,r)*alb*mirrored(N0,V); N=N0; } }
#endif
 ao*=.75+.25*smoothstep(.0,.08,abs(s-.43)); }
#ifndef PLAIN
  else if(m==14){ float mr; vec3 gl; vec3 c1=finish(vMat.y>0?float(vMat.y):max(vX.x,0.),vL*(vC.a>.5?22.:5.),VR*(vC.a>.5?22.:5.),vC.rgb,V,N,mr,gl); alb=c1*.55; em+=(c1*mirrored(N,V)*mr+gl)*ao; sp=.45; }
  else if(m==15){ float f=vC.a>.5?26.:7.; vec3 q=vL*f; float g=gyr(q*2.3)*.5+gyr(q*5.1+1.)*.5, fine=1.-smoothstep(.3,1.1,length(fwidth(q))), n=texture(tNoise,q.xy*.09+q.z*.07).g; vec3 b=vC.rgb; int k=int(max(vX.x,0.)+.5); if(k>0) b=mix(b,FIN[min(k,8)]*(.45+2.2*dot(b,vec3(.3,.6,.1))),.86); if(k==8) b*=.55+.9*(.5+.5*cos(6.283*(gyr(q*.25)*.5+vec3(0.,.33,.67)))); N=bumped(N,VR*f,g*.05*fine); alb=b*(.72+.42*n+.10*g*fine); sp=.12; wrap=.22; em+=alb*mirrored(N,V)*.10; } // gloves, boots and pouches
#endif
  vec3 c;
  if(m==11){ float f=pow(1.-ndv,2.); o=vec4(uAmbSky.rgb*.9+uSunCol.rgb*(.10*f+.25*pow(saturate(dot(N,normalize(vec3(-.3,.7,.6)))),40.)),.07+.38*f); return; }
  if(uIcon>.5){ vec3 L=normalize(vec3(-.5,.8,.7)); float d=saturate(dot(N,L)*.6+.4); c=alb*(d*1.15+.18)+em*.55+vec3(.07)*pow(saturate(dot(N,normalize(L+V))),24.); o=vec4(pow(c/(c*.55+.62),vec3(1./2.2)),1.); return; }
  if(uUseModel>.5&&uDepth<.5){ // viewmodel: lit in view space from the camera's own light
    vec3 P=uCam.xyz; float sh=mix(.35,1.,shadowAt(P,vec3(0,1,0))); vec3 L=normalize(vec3(-.35,.8,.45)); c=alb*(uSunCol.rgb*sh*.62*saturate(dot(N,L)*.65+.35)+mix(uAmbGnd.rgb,uAmbSky.rgb,N.y*.5+.5)*ao);
    int n=int(uMisc.x); for(int i=0;i<n;i++){ float d=distance(uLP[i].xyz,P), a=saturate(1.-d/uLP[i].w); c+=alb*uLC[i].rgb*a*a*.55*(N.y*.3+.7); }
    c+=em+sp*uSunCol.rgb*sh*.16*pow(saturate(dot(N,normalize(L+V))),22.); o=vec4(c,1.); return; }
  c=lit(alb,N,vP,ao,wrap,tr,sp)+em; o=vec4(applyFog(c,vP),1.);
}
)";
inline const std::string VS_SCREEN = GLSL_COMMON + R"(
out vec2 vUV; void main(){ vUV=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(vUV*2.-1.,.99999,1.); }
)";
inline const std::string FS_SKY = GLSL_COMMON + GLSL_SKY + R"(
in vec2 vUV; out vec4 o; uniform mat4 uInv;
float cl(vec2 p){ return texture(tNoise,p).r*.62+texture(tNoise,p*2.7+.3).g*.26+texture(tNoise,p*7.1).r*.12; }
void main(){
  vec4 q=uInv*vec4(vUV*2.-1.,1.,1.); vec3 d=normalize(q.xyz/q.w-uCam.xyz); if(uMisc.w>.5){ o=vec4(waterCol(d),1.); return; } vec3 c=skyBase(d);
  float st=uHorizon.w; vec3 S=uSunReal.xyz, M=uMoon.xyz;
  if(st>.01&&d.y>0.){ vec3 g=d*170.; vec3 id=floor(g); float h=hash12(id.xy+id.z*37.); vec3 f=fract(g)-.5; float tw=.6+.4*sin(TIME*2.+h*90.); c+=vec3(.75,.82,1.)*step(.9915,h)*smoothstep(.34,.0,length(f))*st*tw*smoothstep(0.,.25,d.y)*1.3;
    float mw=texture(tNoise,d.xz/(d.y+.35)*.23+.2).r*smoothstep(.55,.0,abs(dot(d,normalize(vec3(.5,.35,-.75))))); c+=vec3(.10,.09,.19)*mw*mw*st*1.1; }
  float sd=dot(d,S); c+=vec3(2.6,1.9,1.1)*smoothstep(.99935,.9997,sd)*(1.-NIGHT)*smoothstep(-.05,.02,S.y); 
  float md=dot(d,M); if(md>.9985){ vec3 u=normalize(cross(M,vec3(0,1,0))),v=cross(u,M); vec2 p=vec2(dot(d,u),dot(d,v))/.044; float r=length(p); float cr=texture(tNoise,p*.22+.4).r; float a=smoothstep(1.,.95,r); c=mix(c,vec3(.95,.93,.82)*(.50+.75*cr)*(.55+.45*sqrt(max(0.,1.-r*r))),a*NIGHT); }
  c+=vec3(.20,.24,.36)*pow(max(md,0.),90.)*.35*NIGHT;
  if(NIGHT*st>.05&&d.y>.05){ vec2 q=d.xz/(d.y+.25); float a1=0.; vec3 ac=vec3(0.); for(int i=0;i<5;i++){ float h=1.+float(i)*.09; vec2 u=q*h*.10+vec2(TIME*.0025,TIME*.0012); float r=texture(tNoise,u).r; float b=smoothstep(.055,.0,abs(r-.52)); b*=.55+.45*texture(tNoise,q*h*.9+TIME*.01).g; ac+=mix(vec3(.10,.85,.50),vec3(.50,.20,.90),float(i)/4.)*b*(1.-float(i)*.15); } c+=ac*.085*NIGHT*st*smoothstep(.05,.30,d.y)*smoothstep(1.,.55,d.y)*(1.+uFog.w*.6); }
  if(d.y>.015){ vec2 p=d.xz/(d.y+.16)*.105; vec2 mv=vec2(TIME*.0011,TIME*.0005); float n=cl(p+mv), n2=cl(p+mv+S.xz*.012+vec2(0,.004)); float cov=mix(.60,.40,uZenith.w); float a=smoothstep(cov,cov+.20,n);
    float li=saturate(.62+(n-n2)*4.5); vec3 cc=mix(uAmbSky.rgb*1.15+uHorizon.rgb*.25,uSunCol.rgb*.42+uAmbSky.rgb*.9+uHorizon.rgb*.18,li*(1.-.35*a)); cc+=uSunCol.rgb*pow(max(sd,0.),9.)*.22*(1.-a*.6)*(1.-NIGHT); cc=mix(cc,cc*.42,NIGHT*.55);
    c=mix(c,cc,a*.88*smoothstep(.015,.20,d.y)); }
  o=vec4(c,1.);
}
)";
inline const std::string VS_WATER = GLSL_COMMON + R"(
layout(location=0) in vec3 aP; out vec3 vP; void main(){ vP=vec3(uCam.x+aP.x,-.02+.05*sin(TIME*.7),uCam.z+aP.z); gl_Position=uVP*vec4(vP,1.); }
)";
inline const std::string FS_WATER_SEEN = GLSL_COMMON + "in vec3 vP; void main(){ if(!any(greaterThan(abs(vP.xz),vec2(HALF-3.)))&&vP.y-terrainH(vP.xz)<-.05) discard; }";
inline const std::string FS_WATER = GLSL_COMMON + GLSL_LIGHT + R"(
layout(binding=12) uniform sampler2D tDepth; layout(binding=13) uniform sampler2D tCopy; uniform float uSSR;
in vec3 vP; out vec4 o;
float linZ(float d){ return 2.*.08*1500./(1500.+.08-(d*2.-1.)*(1500.-.08)); }
vec4 ssr(vec3 P,vec3 R){
  float t=.6, st=.55; vec2 last=vec2(0.); for(int i=0;i<16;i++){ vec3 q=P+R*t; vec4 c=uVP*vec4(q,1.); if(c.w<.1) return vec4(0.); vec2 uv=c.xy/c.w*.5+.5; if(any(lessThan(uv,vec2(0.)))||any(greaterThan(uv,vec2(1.)))) return vec4(0.); float z=linZ(textureLod(tDepth,uv,0.).r), g=c.w-z; if(g>0.&&g<st*2.2+.6){ float lo=t-st,hi=t; for(int k=0;k<4;k++){ float m=(lo+hi)*.5; vec4 e=uVP*vec4(P+R*m,1.); vec2 w=e.xy/e.w*.5+.5; if(e.w>linZ(textureLod(tDepth,w,0.).r)){ hi=m; uv=w; } else lo=m; } vec2 ed=smoothstep(vec2(0.),vec2(.10),uv)*smoothstep(vec2(1.),vec2(.90),uv); return vec4(min(textureLod(tCopy,uv,0.).rgb,vec3(4.)),ed.x*ed.y); } t+=st; st*=1.32; } return vec4(0.); }
void main(){
  bool out_=any(greaterThan(abs(vP.xz),vec2(HALF-3.))); float dep=out_?13.:vP.y-terrainH(vP.xz); if(dep<-.05) discard;
  if(uMisc.w>.5){ vec2 q=vP.xz; vec3 V=normalize(vP-uCam.xyz); float n1=texture(tNoise,q*.06+TIME*.018).r, n2=texture(tNoise,q*.15-TIME*.025).r, n3=texture(tNoise,q*.033-TIME*.009).g; float up=V.y+(n1-.5)*.34+(n2-.5)*.20, win=smoothstep(.56,.74,up); vec3 sky=(skyBase(normalize(vec3(V.x,max(V.y,.1)+.4,V.z)))*.9+uSunCol.rgb*.10); vec3 w=waterCol(vec3(V.x,.35,V.z)); vec3 c=mix(w*(1.+.9*(n1-.4)),sky*vec3(.62,.95,.98),win); c+=uSunCol.rgb*(pow(saturate(dot(normalize(V+vec3(n1-.5,0,n2-.5)*.5),uSun.xyz)),70.)*1.6+.35*pow(saturate(1.-abs(n1-n3)*3.),12.)); o=vec4(applyFog(c,vP),1.); return; } // the surface from below: a bright round window
  float dist=distance(vP,uCam.xyz); vec2 p=vP.xz; float amp=mix(1.,.25,smoothstep(20.,260.,dist));
  vec3 a=texture(tNoise,p*.045+TIME*.011).rgb, b=texture(tNoise,p*.13-vec2(TIME*.021,TIME*.013)).rgb, c2=texture(tNoise,p*.011+TIME*.003).rgb;
  float e=.012; vec2 g=vec2(texture(tNoise,p*.045+TIME*.011+vec2(e,0)).r-a.r,texture(tNoise,p*.045+TIME*.011+vec2(0,e)).r-a.r)*3.2+vec2(texture(tNoise,p*.13-vec2(TIME*.021,TIME*.013)+vec2(e,0)).r-b.r,texture(tNoise,p*.13-vec2(TIME*.021,TIME*.013)+vec2(0,e)).r-b.r)*1.5;
  vec3 N=normalize(vec3(-g.x*amp,1.,-g.y*amp)); vec3 V=normalize(uCam.xyz-vP); float F=.03+.72*pow(1.-saturate(dot(N,V)),4.5);
  vec3 R=reflect(-V,N); R.y=abs(R.y)+.02; R=normalize(R); vec3 sky=skyBase(R)*.88; { vec2 p2=R.xz/(R.y+.16)*.105+vec2(TIME*.0011,TIME*.0005); float cn=texture(tNoise,p2).r*.7+texture(tNoise,p2*2.7+.3).g*.3; sky=mix(sky,uAmbSky.rgb*1.1+uSunCol.rgb*.38,smoothstep(.50,.72,cn)*.6*smoothstep(.02,.25,R.y)); } if(uSSR>.5&&dist<170.){ vec4 s=ssr(vP,normalize(mix(R,reflect(-V,vec3(0,1,0)),.55))); sky=mix(sky,s.rgb,s.a); }
  vec3 deep=vec3(.010,.050,.066), shal=vec3(.045,.165,.155); vec3 body=mix(shal,deep,saturate(dep*.20))*(uSunCol.rgb*.30+uAmbSky.rgb*1.1);
  vec2 suv=gl_FragCoord.xy/uMisc.yz, ruv=suv+N.xz*.045/(1.+dist*.04)*smoothstep(0.,1.2,dep); if(linZ(textureLod(tDepth,ruv,0.).r)<dist*.92) ruv=suv; vec3 bed=textureLod(tCopy,ruv,0.).rgb; if(uSSR>.5) body=mix(bed*vec3(.72,.95,.95),body,1.-exp(-max(dep,0.)*vec3(.95,.55,.48)));
  vec3 c=mix(body,sky,F); vec3 H=normalize(V+uSun.xyz); c+=uSunCol.rgb*pow(saturate(dot(N,H)),190.)*.55;
  float f=smoothstep(.55,.05,dep+(a.g-.5)*.7+.12*sin(TIME*.9+dep*7.))*smoothstep(.35,.62,b.g+.12); c=mix(c,(uSunCol.rgb*.30+uAmbSky.rgb)*.72,f*.65);
  int n=int(uMisc.x); for(int i=0;i<n;i++){ vec3 L=uLP[i].xyz-vP; float d=length(L), at=saturate(1.-d/uLP[i].w); c+=uLC[i].rgb*at*at*.12*(1.+6.*pow(saturate(dot(N,normalize(V+L/d))),60.)); }
  c+=uSunCol.rgb*pow(saturate(dot(N,normalize(V+uSun.xyz))),900.)*3.*step(.62,b.b); float al=uSSR>.5?smoothstep(-.02,.10,dep):mix(smoothstep(0.,.9,dep)*.80+.12,1.,saturate(F*1.1+dep*.12)); o=vec4(applyFog(c,vP),al);
}
)";
// The same surface with nothing cut out, so hidden pixels are thrown away before they are shaded. Leaves reach it with their depth already settled.
inline const std::string FS_OBJ_WHOLE = [] { std::string s = FS_OBJ; const std::string cut = "if(t.a<.42) discard;"; s.erase(s.find(cut), cut.size()); return s; }();
inline const std::string FS_OBJ_PLAIN = [] { std::string s = FS_OBJ_WHOLE; s.insert(s.find('\n') + 1, "#define PLAIN\n"); return s; }(); // for trees, rocks and leaves, which nobody can upgrade: without the finishes the whole shader runs faster
// Discs: pools, shockwave rings, strike markers, contact shadows.
inline const std::string VS_DISC = GLSL_COMMON + R"(
layout(location=0) in vec3 aP; uniform vec4 uDisc; uniform int uMode; out vec3 vP; out vec2 vQ;
void main(){ vQ=aP.xz; vec3 p=vec3(uDisc.x+aP.x*uDisc.w,uDisc.y,uDisc.z+aP.z*uDisc.w); if(uMode>=2) p.y=terrainH(p.xz)+(uMode==4?.05:.10); vP=p; gl_Position=uVP*vec4(p,1.); }
)";
inline const std::string FS_DISC = GLSL_COMMON + GLSL_LIGHT + R"(
layout(binding=4) uniform sampler2DArray tGround;
in vec3 vP; in vec2 vQ; out vec4 o; uniform int uMode; uniform vec4 uCol; uniform float uK;
void main(){
  float r=length(vQ);
  if(uMode==0){ vec2 p=vP.xz*.10+vec2(TIME*.010,TIME*.006); vec4 t=texture(tGround,vec3(p,4.)); float n=texture(tNoise,vP.xz*.05-TIME*.012).r; float crust=smoothstep(.10,.55,t.r-n*.35+.08); vec3 hot=mix(vec3(2.6,.85,.10),vec3(1.7,.30,.03),n); vec3 c=mix(hot,vec3(.10,.020,.010)+hot*.09,crust)*(.85+.15*sin(TIME*1.1+n*9.)); o=vec4(applyFog(c,vP),1.); }
  else if(uMode==1){ vec2 g=vP.xz*.09; float n=texture(tNoise,g+vec2(TIME*.013,0)).r, m=texture(tNoise,g*2.3-vec2(0,TIME*.02)).g; float b=smoothstep(.62,.70,texture(tNoise,vP.xz*.31+TIME*.015).r); vec3 c=mix(vec3(.10,.018,.20),vec3(.50,.11,.85),smoothstep(.35,.75,n*.6+m*.5))*(.45+.4*uAmbSky.g); c+=vec3(.75,.25,1.25)*b*.55; o=vec4(applyFog(c,vP),.93); }
  else if(uMode==5){ // ice: deep blue, white cracks, the sky in it
    vec3 V=normalize(uCam.xyz-vP); vec2 p=vP.xz; vec4 t=texture(tGround,vec3(p*.055,4.)), t2=texture(tGround,vec3(p*.17,3.)); vec3 N=normalize(vec3((t.g-.5)*.10,1.,(t.b-.5)*.10)); float cr=smoothstep(.10,.02,t.r)*.8+smoothstep(.06,.01,t2.r)*.25; float sn=smoothstep(.52,.74,texture(tNoise,p*.031).r+texture(tNoise,p*.2).g*.16);
    float F=.05+.75*pow(1.-saturate(dot(N,V)),4.); vec3 R=reflect(-V,N); R.y=abs(R.y)+.02; vec3 al=mix(vec3(.05,.17,.27),vec3(.16,.38,.50),t.a*.7+texture(tNoise,p*.08).r*.3); al=mix(al,vec3(.62,.76,.86),cr); al=mix(al,uGround[6].rgb*1.1,sn); vec3 c=lit(al,N,vP,1.,.1,0.,.7); c=mix(c,skyBase(normalize(R)),F*(1.-sn)*(1.-cr*.5)); o=vec4(applyFog(c,vP),smoothstep(1.,.93,r+(texture(tNoise,p*.12).r-.5)*.16)); }
  else if(uMode==7){ // syrup: thick, pink, folding over itself
    vec2 p=vP.xz*.11; float n=texture(tNoise,p+vec2(TIME*.006,0.)).r, m=texture(tNoise,p*2.1+vec2(n*.35,-TIME*.008)).g; float f=smoothstep(.30,.72,n*.55+m*.5); vec3 N=normalize(vec3((n-.5)*.9,1.,(m-.5)*.9)), V=normalize(uCam.xyz-vP); vec3 al=mix(vec3(.62,.08,.26),vec3(.98,.42,.62),f); vec3 c=lit(al,N,vP,1.,.3,0.,.8); vec3 R=reflect(-V,N); R.y=abs(R.y)+.02; c=mix(c,skyBase(normalize(R)),.10+.45*pow(1.-saturate(dot(N,V)),4.)); o=vec4(applyFog(c,vP),smoothstep(1.,.95,r)); }
  else if(uMode==6){ // quicksand: a slow spiral
    float a=atan(vQ.y,vQ.x); float sw=.5+.5*sin(a*3.+r*13.-TIME*1.1+texture(tNoise,vP.xz*.12).r*4.); float gr=texture(tNoise,vP.xz*.55+TIME*.02).g; vec3 al=uGround[7].rgb*mix(.52,.92,sw*.6+gr*.4)*mix(.55,1.,smoothstep(.0,.55,r)); vec3 c=lit(al,normalize(vec3(cos(a*3.+r*13.-TIME*1.1)*.18,1.,.1)),vP,1.,.1,0.,.10); o=vec4(applyFog(c,vP),smoothstep(1.,.88,r)); }
  else if(uMode==2){ float a=smoothstep(.80,.93,r)*smoothstep(1.,.95,r); a*=.65+.35*texture(tNoise,vP.xz*.2).r; o=vec4(uCol.rgb*2.,a*uCol.a); }
  else if(uMode==3){ float ring=smoothstep(.90,.95,r)*smoothstep(1.,.96,r); float fill=smoothstep(uK,uK-.05,r)*.38; float s=step(.5,fract(atan(vQ.y,vQ.x)*1.9099+TIME*.4))*.6+.4; o=vec4(uCol.rgb*1.7,saturate(ring*s+fill)*uCol.a); }
  else { float a=smoothstep(1.,.1,r); o=vec4(0.,0.,0.,a*a*uCol.a); }
  if(r>1.) discard;
}
)";
inline const std::string VS_WALL = GLSL_COMMON + R"(
uniform vec4 uA,uB; uniform float uLay; out vec3 vP; out vec2 vUV; void main(){ vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1); vP=mix(uA.xyz,uB.xyz,q.x); if(uLay>.5) vP.z+=(q.y*2.-1.)*uA.w; else vP.y+=q.y*uA.w; vUV=vec2(q.x*uB.w,q.y); gl_Position=uVP*vec4(vP,1.); }
)";
inline const std::string FS_WALL = GLSL_COMMON + GLSL_LIGHT + R"(
in vec3 vP; in vec2 vUV; out vec4 o; uniform vec4 uCol; uniform float uLay;
void main(){
  if(uCol.a>2.5){ vec3 V=normalize(uCam.xyz-vP); vec2 q=uLay>.5?vP.xz:vec2(vP.x+vP.z,vP.y); float k1=texture(tNoise,q*.085+vec2(TIME*.020,TIME*.011)).r, k2=texture(tNoise,q*.103-vec2(TIME*.016,-TIME*.014)).r, lace=pow(saturate(1.-abs(k1-k2)*2.),7.)*.45; vec3 day=uSunCol.rgb*.34+uAmbSky.rgb*.9; float a=.24, top=uLay>.5?0.:smoothstep(.965,.99,vUV.y);
    vec3 c=uCol.rgb*(day*.75+.05)*(.8+.35*k1); if(uLay>.5){ vec3 N=normalize(vec3((k1-.5)*.5,1.,(k2-.5)*.5)); float F=pow(1.-saturate(abs(dot(N,V))),4.); c=mix(c,uHorizon.rgb*.9+uZenith.rgb*.3,F*.7); c+=uSunCol.rgb*pow(saturate(dot(reflect(-V,N),uSun.xyz)),160.)*2.; a=.34+.45*F; } else { float F=pow(1.-saturate(abs(V.x)+abs(V.z)),2.); a+=.25*F+.10*(1.-vUV.y); }
    c+=lace*(uSunCol.rgb*.22+vec3(.03,.10,.13)); a+=lace*.16; c+=top*vec3(.5,.8,.9)*(day*.6+.1); a=max(a,top*.75); o=vec4(applyFog(c,vP),saturate(a)); return; } // sea water behind glass
  float n=texture(tNoise,vUV*vec2(.05,.35)+vec2(TIME*.012,-TIME*.02)).r, m=texture(tNoise,vUV*vec2(.13,.5)-TIME*.017).g; float edge=smoothstep(.955,.985,vUV.y)+smoothstep(.05,.0,vUV.y)*.8; float a=.030+.13*smoothstep(.45,.75,n*.6+m*.45)*(1.-vUV.y*.55)+edge*.42;
  if(uCol.a>1.2) a=(.10+.42*smoothstep(.35,.75,n*.6+m*.45))*pow(1.-vUV.y,1.3)*smoothstep(0.,9.,vUV.x)*smoothstep(68.,59.,vUV.x); // mist, not glass: thick below and nothing at the top
  if(uCol.a>1.8){ float q=vP.x*.71+vP.z*.71, r_=vP.x*-.71+vP.z*.71; n=texture(tNoise,vec2(q*.03+r_*.021+TIME*.012,vP.y*.022-TIME*.02)).r; m=texture(tNoise,vec2(r_*.05-q*.034-TIME*.017,vP.y*.05-TIME*.014)).g; a=(.20+.48*smoothstep(.35,.75,n*.6+m*.45))*pow(1.-vUV.y,1.25)*smoothstep(225.,140.,distance(vP.xz,uCam.xz)); } // far away it thins out instead of ending in an edge
  vec3 c=mix(uCol.rgb,uCol.brg,smoothstep(.4,.7,m)*.45)*mix(.75,1.15,NIGHT); o=vec4(applyFog(c,vP),a); }
)";
inline const std::string VS_PART = GLSL_COMMON + R"(
layout(location=0) in vec4 aA; layout(location=1) in vec4 aC; layout(location=2) in vec4 aX; uniform vec3 uRight,uUp; out vec2 vQ; out vec4 vC; flat out int vT; flat out float vSize; out vec3 vP;
void main(){ vSize=aA.w; vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1)*2.-1.; vQ=q; float c=cos(aX.y),s=sin(aX.y); vec2 r=mat2(c,s,-s,c)*q; vP=aA.xyz+(uRight*r.x+uUp*r.y)*aA.w; vC=aC; vT=int(aX.x); gl_Position=uVP*vec4(vP,1.); }
)";
inline const std::string FS_PART = GLSL_COMMON + GLSL_SKY + R"(
in vec2 vQ; in vec4 vC; flat in int vT; flat in float vSize; in vec3 vP; out vec4 o; layout(binding=12) uniform sampler2D tDepth; uniform float uSoft;
void main(){ float r=length(vQ), a=0.; vec3 c=vC.rgb;
  if(vT==0){ a=smoothstep(1.,0.,r); a*=a; // glow; a big one fades out where it meets the ground instead of being cut off
    if(uSoft>.5&&vSize>1.){ float d=texelFetch(tDepth,ivec2(gl_FragCoord.xy),0).r; float z=2.*.08*1500./(1500.+.08-(d*2.-1.)*(1500.-.08)); a*=saturate((z-1./gl_FragCoord.w)/((vSize-1.)*.6)); } }
  else if(vT==1){ vec2 q=vQ*1.25; q.y-=.12; q.y-=sqrt(abs(q.x))*.42; a=smoothstep(.75,.68,length(q)); c*=1.; } // heart
  else if(vT==2){ float n=texture(tNoise,vQ*.22+vC.rg+vP.xz*.02).r; a=smoothstep(1.,.15,r+n*.55-.2)*.55; c*=uAmbSky.rgb*1.3+uSunCol.rgb*.35+vC.rgb*.25; } // smoke
  else if(vT==3){ float s=pow(max(0.,1.-abs(vQ.x)),9.)+pow(max(0.,1.-abs(vQ.y)),9.); a=saturate(s*(1.-r)); } // sparkle
  else if(vT==4){ a=smoothstep(1.,.9,r)*smoothstep(.72,.82,r); } // ring
  else if(vT==5){ a=smoothstep(.55,.45,length(vQ*vec2(1.,2.1)+vec2(0.,vQ.x*vQ.x*.6))); c*=uAmbSky.rgb*1.4+uSunCol.rgb*.5; } // petal
  else { a=smoothstep(1.,.0,abs(vQ.x)*6.)*smoothstep(1.,.4,abs(vQ.y)); } // streak
  if(a<.003) discard; float d=distance(vP,uCam.xyz); o=vec4(c,a*vC.a*smoothstep(.25,.9,d)); }
)";
inline const std::string FS_DOWN = R"(#version 420 core
in vec2 vUV; out vec4 o; layout(binding=7) uniform sampler2D tScene; uniform vec2 uTexel; uniform float uFirst;
void main(){ vec3 c=vec3(0.); for(int y=0;y<2;y++)for(int x=0;x<2;x++){ vec3 s=texture(tScene,vUV+(vec2(x,y)*2.-1.)*uTexel).rgb; if(uFirst>.5){ s=min(s,vec3(6.)); float l=max(s.r,max(s.g,s.b)); s*=smoothstep(.75,1.8,l); } c+=s; } o=vec4(c*.25,1.); }
)";
inline const std::string FS_UP = R"(#version 420 core
in vec2 vUV; out vec4 o; layout(binding=7) uniform sampler2D tScene; uniform vec2 uTexel;
void main(){ vec3 c=texture(tScene,vUV).rgb*4.; vec2 t=uTexel; c+=(texture(tScene,vUV+vec2(t.x,0)).rgb+texture(tScene,vUV-vec2(t.x,0)).rgb+texture(tScene,vUV+vec2(0,t.y)).rgb+texture(tScene,vUV-vec2(0,t.y)).rgb)*2.; c+=texture(tScene,vUV+t).rgb+texture(tScene,vUV-t).rgb+texture(tScene,vUV+vec2(t.x,-t.y)).rgb+texture(tScene,vUV+vec2(-t.x,t.y)).rgb; o=vec4(c/16.,1.); }
)";
inline const std::string FS_POST = R"(#version 420 core
in vec2 vUV; out vec4 o; layout(binding=7) uniform sampler2D tScene; layout(binding=8) uniform sampler2D tBloom;
layout(binding=14) uniform sampler2D tRays; uniform float uRay,uHeat; uniform vec3 uRayCol;
uniform vec2 uTexel; uniform float uExposure,uHurt,uBlack,uUnder,uTime,uGloom,uCold; uniform vec3 uTintP;
vec3 tone(vec3 x){ x*=uExposure; return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
float L(vec3 c){ return dot(sqrt(tone(c)),vec3(.3,.59,.11)); }
void main(){
  vec2 uv=vUV; if(uUnder>.5) uv+=vec2(sin(uv.y*22.+uTime*2.),cos(uv.x*18.+uTime*1.7))*.0025;
  if(uHeat>.01) uv+=vec2(sin(uv.y*95.+uTime*5.5)+sin(uv.y*41.-uTime*3.1),0.)*.00055*uHeat*smoothstep(.25,.52,uv.y)*smoothstep(.78,.55,uv.y);
  vec3 M=texture(tScene,uv).rgb; float lM=L(M),lNW=L(textureOffset(tScene,uv,ivec2(-1,-1)).rgb),lNE=L(textureOffset(tScene,uv,ivec2(1,-1)).rgb),lSW=L(textureOffset(tScene,uv,ivec2(-1,1)).rgb),lSE=L(textureOffset(tScene,uv,ivec2(1,1)).rgb);
  float lo=min(lM,min(min(lNW,lNE),min(lSW,lSE))),hi=max(lM,max(max(lNW,lNE),max(lSW,lSE)));
  if(hi-lo>max(.035,hi*.10)){ vec2 d=vec2(-((lNW+lNE)-(lSW+lSE)),(lNW+lSW)-(lNE+lSE)); float rd=max((lNW+lNE+lSW+lSE)*.03125,.0078); d=clamp(d/(min(abs(d.x),abs(d.y))+rd),-6.,6.)*uTexel; vec3 A=.5*(texture(tScene,uv+d*(1./3.-.5)).rgb+texture(tScene,uv+d*(2./3.-.5)).rgb); vec3 B=A*.5+.25*(texture(tScene,uv-d*.5).rgb+texture(tScene,uv+d*.5).rgb); float lB=L(B); M=(lB<lo||lB>hi)?A:B; }
  else { vec3 n=(textureOffset(tScene,uv,ivec2(1,0)).rgb+textureOffset(tScene,uv,ivec2(-1,0)).rgb+textureOffset(tScene,uv,ivec2(0,1)).rgb+textureOffset(tScene,uv,ivec2(0,-1)).rgb)*.25; M=max(M+(M-n)*.35,0.); }
  vec3 c=M+texture(tBloom,uv).rgb*.24; if(uRay>0.) c+=uRayCol*texture(tRays,uv).r*uRay; if(uUnder>.5) c*=vec3(.90,1.,1.02);
  c=tone(c); float l=dot(c,vec3(.3,.59,.11)); c=mix(vec3(l),c,1.14); c=mix(c,c*c*(3.-2.*c),.28); c=mix(c*vec3(.90,.97,1.10),c*vec3(1.05,1.,.93),smoothstep(0.,.65,l));
  c=pow(c,vec3(1./2.2)); vec2 q=vUV-.5; float v=dot(q,q); c*=1.-v*.55; c=mix(c,vec3(.45,.02,.03)*(l+.25),uHurt*smoothstep(.08,.5,v)); c=mix(c,vec3(.01,.01,.035),uGloom*smoothstep(.02,.42,v)); c=mix(c,vec3(.70,.86,1.),uCold*smoothstep(.10,.55,v+.10*fract(sin(dot(floor(vUV*90.),vec2(12.9,78.2)))*43758.5)*uCold)*.85);
  c+=(fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)-.5)/200.; o=vec4(c*(1.-uBlack),1.);
}
)";
// Alchemy-style ambient occlusion at half size, from depth alone.
inline const std::string FS_AO = GLSL_COMMON + R"(
in vec2 vUV; out vec4 o; layout(binding=12) uniform sampler2D tDepth; uniform vec3 uRay0, uRayX, uRayY; uniform float uAspect;
vec3 wp(vec2 uv){ float d=textureLod(tDepth,uv,0.).r; return uCam.xyz+(uRay0+uRayX*uv.x+uRayY*uv.y)*(2.*.08*1500./(1500.+.08-(d*2.-1.)*(1500.-.08))); }
void main(){
  float d0=textureLod(tDepth,vUV,0.).r; float Z=1./(1.0001-d0); if(d0>=.99999||d0<.01){ o=vec4(1.,Z,0.,1.); return; } vec3 P=wp(vUV); float z=distance(P,uCam.xyz); if(z>75.){ o=vec4(1.,Z,0.,1.); return; }
  vec2 e=1./vec2(textureSize(tDepth,0)); vec3 a=wp(vUV+vec2(e.x*2.,0))-P,b=P-wp(vUV-vec2(e.x*2.,0)),c=wp(vUV+vec2(0,e.y*2.))-P,d=P-wp(vUV-vec2(0,e.y*2.));
  vec3 dx=dot(a,a)<dot(b,b)?a:b, dy=dot(c,c)<dot(d,d)?c:d; vec3 N=normalize(cross(dx,dy)); if(dot(N,uCam.xyz-P)<0.) N=-N; N=normalize(N+vec3(0.,.35,0.));
  float R=.75, sr=min(R/z*.85,.16), ph=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))*6.283, s=0.;
  for(int i=0;i<8;i++){ float k=(float(i)+.5)/8.; float an=ph+float(i)*2.4; vec2 uv=vUV+vec2(cos(an)/uAspect,sin(an))*sr*k; vec3 v=wp(uv)-P; float vv=dot(v,v); s+=max(0.,dot(v,N)-.012*z*.2-.02)/(vv+.05)*step(vv,R*R*2.2); }
  o=vec4(mix(clamp(1.-s*.144,0.,1.),1.,smoothstep(50.,75.,z)),Z,0.,1.); // the depth travels along for the blur
}
)";
inline const std::string FS_AOBLUR = R"(#version 420 core
in vec2 vUV; out vec4 o; layout(binding=14) uniform sampler2D tAO; layout(binding=12) uniform sampler2D tDepth; uniform vec2 uTexel;
void main(){ float d=textureLod(tDepth,vUV,0.).r; if(d>=.99999||d<.01) discard; float z=1./(1.0001-d), s=0., w=0.; for(int y=-1;y<=1;y+=2)for(int x=-1;x<=1;x+=2){ vec2 u=vUV+vec2(x,y)*uTexel; vec4 k=1./(.05+abs(textureGather(tAO,u,1)-z)/z*12.); s+=dot(textureGather(tAO,u,0),k); w+=dot(k,vec4(1.)); } float a=s/w; o=vec4(mix(vec3(.10,.09,.16),vec3(1.),a),1.); }
)";
inline const std::string FS_RAYMASK = GLSL_COMMON + R"(
in vec2 vUV; out vec4 o; layout(binding=12) uniform sampler2D tDepth; layout(binding=7) uniform sampler2D tScene; uniform vec2 uSunUV; uniform float uAspect;
void main(){ float r=length((vUV-uSunUV)*vec2(uAspect,1.)); float l=dot(min(texture(tScene,vUV).rgb,vec3(3.)),vec3(.33)); o=vec4(step(.99999,textureLod(tDepth,vUV,0.).r)*smoothstep(.75,.0,r)*(.25+l)); }
)";
inline const std::string FS_RAYBLUR = R"(#version 420 core
in vec2 vUV; out vec4 o; layout(binding=14) uniform sampler2D tRays; uniform vec2 uSunUV; uniform float uLen;
void main(){ vec2 d=(uSunUV-vUV)*uLen/14.; float j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); vec2 u=vUV+d*j; float s=0.,w=1.,t=0.; for(int i=0;i<14;i++){ s+=texture(tRays,u).r*w; t+=w; w*=.94; u+=d; } o=vec4(s/t); }
)";
inline const std::string VS_UI = R"(#version 420 core
layout(location=0) in vec4 aP; layout(location=1) in vec4 aC; layout(location=2) in vec4 aX; uniform vec2 uView; out vec2 vUV; out vec4 vC; out vec4 vX;
void main(){ vUV=aP.zw; vC=aC; vX=aX; gl_Position=vec4(aP.x/uView.x*2.-1.,1.-aP.y/uView.y*2.,0.,1.); }
)";
// aX.x: 0 rounded box, 1 text, 2 icon, 3 map, 4 outline box, 5 arc. y radius or softness; zw size.
inline const std::string FS_UI = R"(#version 420 core
in vec2 vUV; in vec4 vC; in vec4 vX; out vec4 o; layout(binding=9) uniform sampler2D tFont; layout(binding=10) uniform sampler2D tIcons; layout(binding=11) uniform sampler2D tMap;
float box(vec2 p,vec2 b,float r){ vec2 q=abs(p)-b+r; return length(max(q,0.))+min(max(q.x,q.y),0.)-r; }
void main(){ int m=int(vX.x+.5);
  if(m==1){ float d=texture(tFont,vUV).r; float w=fwidth(d)*.75; float a=smoothstep(.5-w,.5+w,d-vX.z); o=vec4(vC.rgb,vC.a*(vX.y>0.?smoothstep(.5-vX.y,.5,d):a)); }
  else if(m==2) { o=texture(tIcons,vUV)*vC; }
  else if(m==3) { o=texture(tMap,vUV)*vC; float d=box((vX.zw)*0.,vec2(1.),0.); o.a=vC.a; }
  else { vec2 p=(vUV-.5)*vX.zw; float d=box(p,vX.zw*.5-1.,vX.y); float a=smoothstep(.75,-.75,d); if(m==4) a*=smoothstep(-3.2,-1.7,d); o=vec4(vC.rgb,vC.a*a); }
}
)";
