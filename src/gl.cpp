#include "gl.h"
#include <cstdio>
#define X(t, n) t p_##n;
GL_FUNCS(X)
PFNGLACTIVETEXTUREPROC p_glActiveTexture;
#undef X
void fatal(const std::string& msg) {
    fprintf(stderr, "FATAL: %s\n", msg.c_str());
    if (FILE* f = fopen("error.log", "w")) { fputs(msg.c_str(), f); fclose(f); }
    if (!GetConsoleWindow()) MessageBoxA(nullptr, msg.substr(0, 1500).c_str(), "Gloamherd", MB_ICONERROR);
    ExitProcess(1);
}
bool loadGL() {
    bool ok = true;
#define X(t, n) p_##n = reinterpret_cast<t>(reinterpret_cast<void*>(wglGetProcAddress(#n))); ok = ok && p_##n;
    GL_FUNCS(X)
    X(PFNGLACTIVETEXTUREPROC, glActiveTexture)
#undef X
    return ok;
}
static GLuint compile(const char* name, GLenum type, const std::string& src) {
    GLuint s = glCreateShader(type);
    const char* p = src.c_str();
    glShaderSource(s, 1, &p, nullptr);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[4096]; glGetShaderInfoLog(s, sizeof log, nullptr, log); fatal(std::string("shader ") + name + (type == GL_VERTEX_SHADER ? " (vs)\n" : " (fs)\n") + log); }
    return s;
}
void Program::build(const char* name, const std::string& vs, const std::string& fs) {
    id = glCreateProgram();
    GLuint a = compile(name, GL_VERTEX_SHADER, vs), b = compile(name, GL_FRAGMENT_SHADER, fs);
    glAttachShader(id, a); glAttachShader(id, b); glLinkProgram(id);
    GLint ok; glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) { char log[4096]; glGetProgramInfoLog(id, sizeof log, nullptr, log); fatal(std::string("link ") + name + "\n" + log); }
    glDeleteShader(a); glDeleteShader(b);
    GLuint bi = glGetUniformBlockIndex(id, "Frame");
    if (bi != GL_INVALID_INDEX) glUniformBlockBinding(id, bi, 0);
    use();
    // Fixed sampler units shared by every program.
    const char* units[] = {"tHeight", "tBiomeA", "tBiomeB", "tNoise", "tGround", "tLeaf", "tShadow", "tScene", "tBloom", "tFont", "tIcons", "tMap"}; { GLint l = loc("tBiomeC"); if (l >= 0) glUniform1i(l, 16); }
    for (int i = 0; i < 12; i++) { GLint l = loc(units[i]); if (l >= 0) glUniform1i(l, i); }
}
GLuint makeTex(int w, int h, GLint internal, GLenum fmt, GLenum type, const void* data, GLint filter, GLint wrap, bool mips) {
    GLuint t; glGenTextures(1, &t); glActiveTexture(GL_TEXTURE15); glBindTexture(GL_TEXTURE_2D, t);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, fmt, type, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mips ? GL_LINEAR_MIPMAP_LINEAR : filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    if (mips) glGenerateMipmap(GL_TEXTURE_2D);
    return t;
}
void bindTex(int unit, GLenum target, GLuint tex) { glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(target, tex); }
