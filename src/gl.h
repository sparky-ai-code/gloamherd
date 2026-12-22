#pragma once
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef near
#undef far
#undef small
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/wglext.h>
#include <string>
#include <vector>
#include "math.h"
#define GL_FUNCS(X) \
 X(PFNGLCREATESHADERPROC,glCreateShader) X(PFNGLSHADERSOURCEPROC,glShaderSource) X(PFNGLCOMPILESHADERPROC,glCompileShader) \
 X(PFNGLGETSHADERIVPROC,glGetShaderiv) X(PFNGLGETSHADERINFOLOGPROC,glGetShaderInfoLog) X(PFNGLCREATEPROGRAMPROC,glCreateProgram) \
 X(PFNGLATTACHSHADERPROC,glAttachShader) X(PFNGLLINKPROGRAMPROC,glLinkProgram) X(PFNGLGETPROGRAMIVPROC,glGetProgramiv) \
 X(PFNGLGETPROGRAMINFOLOGPROC,glGetProgramInfoLog) X(PFNGLUSEPROGRAMPROC,glUseProgram) X(PFNGLDELETESHADERPROC,glDeleteShader) \
 X(PFNGLGETUNIFORMLOCATIONPROC,glGetUniformLocation) X(PFNGLUNIFORM1IPROC,glUniform1i) X(PFNGLUNIFORM1FPROC,glUniform1f) \
 X(PFNGLUNIFORM2FPROC,glUniform2f) X(PFNGLUNIFORM3FPROC,glUniform3f) X(PFNGLUNIFORM4FPROC,glUniform4f) \
 X(PFNGLUNIFORMMATRIX4FVPROC,glUniformMatrix4fv) X(PFNGLGENBUFFERSPROC,glGenBuffers) X(PFNGLBINDBUFFERPROC,glBindBuffer) \
 X(PFNGLBUFFERDATAPROC,glBufferData) X(PFNGLBUFFERSUBDATAPROC,glBufferSubData) X(PFNGLBINDBUFFERBASEPROC,glBindBufferBase) \
 X(PFNGLGENVERTEXARRAYSPROC,glGenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC,glBindVertexArray) \
 X(PFNGLENABLEVERTEXATTRIBARRAYPROC,glEnableVertexAttribArray) X(PFNGLVERTEXATTRIBPOINTERPROC,glVertexAttribPointer) \
 X(PFNGLVERTEXATTRIBDIVISORPROC,glVertexAttribDivisor) X(PFNGLDRAWELEMENTSINSTANCEDPROC,glDrawElementsInstanced) \
 X(PFNGLDRAWARRAYSINSTANCEDPROC,glDrawArraysInstanced) X(PFNGLDRAWELEMENTSINSTANCEDBASEINSTANCEPROC,glDrawElementsInstancedBaseInstance) \
 X(PFNGLGENFRAMEBUFFERSPROC,glGenFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC,glBindFramebuffer) \
 X(PFNGLFRAMEBUFFERTEXTURE2DPROC,glFramebufferTexture2D) X(PFNGLFRAMEBUFFERTEXTURELAYERPROC,glFramebufferTextureLayer) \
 X(PFNGLCHECKFRAMEBUFFERSTATUSPROC,glCheckFramebufferStatus) X(PFNGLDELETEFRAMEBUFFERSPROC,glDeleteFramebuffers) \
 X(PFNGLGENERATEMIPMAPPROC,glGenerateMipmap) X(PFNGLTEXIMAGE3DPROC,glTexImage3D) X(PFNGLTEXSUBIMAGE3DPROC,glTexSubImage3D) \
 X(PFNGLGETUNIFORMBLOCKINDEXPROC,glGetUniformBlockIndex) X(PFNGLUNIFORMBLOCKBINDINGPROC,glUniformBlockBinding) \
 X(PFNGLBLITFRAMEBUFFERPROC,glBlitFramebuffer) X(PFNGLBLENDFUNCSEPARATEPROC,glBlendFuncSeparate) \
 X(PFNGLGENQUERIESPROC,glGenQueries) X(PFNGLBEGINQUERYPROC,glBeginQuery) X(PFNGLENDQUERYPROC,glEndQuery) X(PFNGLGETQUERYOBJECTUI64VPROC,glGetQueryObjectui64v) X(PFNGLQUERYCOUNTERPROC,glQueryCounter) X(PFNGLBEGINCONDITIONALRENDERPROC,glBeginConditionalRender) X(PFNGLENDCONDITIONALRENDERPROC,glEndConditionalRender)
#define X(t, n) extern t p_##n;
GL_FUNCS(X)
extern PFNGLACTIVETEXTUREPROC p_glActiveTexture;
#undef X
#define glCreateShader p_glCreateShader
#define glShaderSource p_glShaderSource
#define glCompileShader p_glCompileShader
#define glGetShaderiv p_glGetShaderiv
#define glGetShaderInfoLog p_glGetShaderInfoLog
#define glCreateProgram p_glCreateProgram
#define glAttachShader p_glAttachShader
#define glLinkProgram p_glLinkProgram
#define glGetProgramiv p_glGetProgramiv
#define glGetProgramInfoLog p_glGetProgramInfoLog
#define glUseProgram p_glUseProgram
#define glDeleteShader p_glDeleteShader
#define glGetUniformLocation p_glGetUniformLocation
#define glUniform1i p_glUniform1i
#define glUniform1f p_glUniform1f
#define glUniform2f p_glUniform2f
#define glUniform3f p_glUniform3f
#define glUniform4f p_glUniform4f
#define glUniformMatrix4fv p_glUniformMatrix4fv
#define glGenBuffers p_glGenBuffers
#define glBindBuffer p_glBindBuffer
#define glBufferData p_glBufferData
#define glBufferSubData p_glBufferSubData
#define glBindBufferBase p_glBindBufferBase
#define glGenVertexArrays p_glGenVertexArrays
#define glBindVertexArray p_glBindVertexArray
#define glEnableVertexAttribArray p_glEnableVertexAttribArray
#define glVertexAttribPointer p_glVertexAttribPointer
#define glVertexAttribDivisor p_glVertexAttribDivisor
#define glDrawElementsInstanced p_glDrawElementsInstanced
#define glDrawArraysInstanced p_glDrawArraysInstanced
#define glDrawElementsInstancedBaseInstance p_glDrawElementsInstancedBaseInstance
#define glGenFramebuffers p_glGenFramebuffers
#define glBindFramebuffer p_glBindFramebuffer
#define glFramebufferTexture2D p_glFramebufferTexture2D
#define glFramebufferTextureLayer p_glFramebufferTextureLayer
#define glCheckFramebufferStatus p_glCheckFramebufferStatus
#define glDeleteFramebuffers p_glDeleteFramebuffers
#define glGenerateMipmap p_glGenerateMipmap
#define glTexImage3D p_glTexImage3D
#define glTexSubImage3D p_glTexSubImage3D
#define glGetUniformBlockIndex p_glGetUniformBlockIndex
#define glUniformBlockBinding p_glUniformBlockBinding
#define glBlitFramebuffer p_glBlitFramebuffer
#define glBlendFuncSeparate p_glBlendFuncSeparate
#define glGenQueries p_glGenQueries
#define glBeginQuery p_glBeginQuery
#define glEndQuery p_glEndQuery
#define glGetQueryObjectui64v p_glGetQueryObjectui64v
#define glQueryCounter p_glQueryCounter
#define glBeginConditionalRender p_glBeginConditionalRender
#define glEndConditionalRender p_glEndConditionalRender
#define glActiveTexture p_glActiveTexture

bool loadGL();
[[noreturn]] void fatal(const std::string& msg);

struct Program {
    GLuint id = 0;
    void build(const char* name, const std::string& vs, const std::string& fs);
    void use() const { glUseProgram(id); }
    GLint loc(const char* n) const { return glGetUniformLocation(id, n); }
    void set(const char* n, int v) const { glUniform1i(loc(n), v); }
    void set(const char* n, float v) const { glUniform1f(loc(n), v); }
    void set(const char* n, vec2 v) const { glUniform2f(loc(n), v.x, v.y); }
    void set(const char* n, vec3 v) const { glUniform3f(loc(n), v.x, v.y, v.z); }
    void set(const char* n, vec4 v) const { glUniform4f(loc(n), v.x, v.y, v.z, v.w); }
    void set(const char* n, const mat4& v) const { glUniformMatrix4fv(loc(n), 1, GL_FALSE, v.m); }
};
GLuint makeTex(int w, int h, GLint internal, GLenum fmt, GLenum type, const void* data, GLint filter, GLint wrap, bool mips = false);
void bindTex(int unit, GLenum target, GLuint tex);
