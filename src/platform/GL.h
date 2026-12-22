#pragma once
// Минимальный загрузчик OpenGL 3.3 Core: только нужные функции.
// Определения функций берутся из opengl32 (1.1), остальное — через glfwGetProcAddress.

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <GL/gl.h>
#include <cstddef>
#include <cstdint>

// typedef'ы для современного GL (в старом gl.h их нет)
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef char GLboolean_ext;
typedef unsigned int GLenum_ext;

#ifndef APIENTRY
#define APIENTRY __stdcall
#endif

// Константы
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_FRAMEBUFFER 0x8D40
#define GL_RENDERBUFFER 0x8D41
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_DEPTH_COMPONENT 0x1902
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_TEXTURE0 0x84C0
#define GL_DEPTH24_STENCIL8 0x88F0
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_TEXTURE_COMPARE_MODE 0x884C
#define GL_COMPARE_REF_TO_TEXTURE 0x884E
#define GL_TEXTURE_COMPARE_FUNC 0x884D
#define GL_LEQUAL 0x0203
#define GL_TEXTURE2 0x84C2
#define GL_MULTISAMPLE 0x809D

namespace c18 { namespace glx {

using PFN_glCreateShader = GLuint(APIENTRY*)(GLenum);
using PFN_glShaderSource = void(APIENTRY*)(GLuint, GLsizei, const GLchar* const*, const GLint*);
using PFN_glCompileShader = void(APIENTRY*)(GLuint);
using PFN_glGetShaderiv = void(APIENTRY*)(GLuint, GLenum, GLint*);
using PFN_glGetShaderInfoLog = void(APIENTRY*)(GLuint, GLsizei, GLsizei*, GLchar*);
using PFN_glCreateProgram = GLuint(APIENTRY*)();
using PFN_glAttachShader = void(APIENTRY*)(GLuint, GLuint);
using PFN_glLinkProgram = void(APIENTRY*)(GLuint);
using PFN_glGetProgramiv = void(APIENTRY*)(GLuint, GLenum, GLint*);
using PFN_glGetProgramInfoLog = void(APIENTRY*)(GLuint, GLsizei, GLsizei*, GLchar*);
using PFN_glUseProgram = void(APIENTRY*)(GLuint);
using PFN_glGetUniformLocation = GLint(APIENTRY*)(GLuint, const GLchar*);
using PFN_glUniform1i = void(APIENTRY*)(GLint, GLint);
using PFN_glUniform1f = void(APIENTRY*)(GLint, GLfloat);
using PFN_glUniform3f = void(APIENTRY*)(GLint, GLfloat, GLfloat, GLfloat);
using PFN_glUniform4f = void(APIENTRY*)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
using PFN_glUniformMatrix4fv = void(APIENTRY*)(GLint, GLsizei, GLboolean, const GLfloat*);
using PFN_glGenVertexArrays = void(APIENTRY*)(GLsizei, GLuint*);
using PFN_glBindVertexArray = void(APIENTRY*)(GLuint);
using PFN_glDeleteVertexArrays = void(APIENTRY*)(GLsizei, const GLuint*);
using PFN_glGenBuffers = void(APIENTRY*)(GLsizei, GLuint*);
using PFN_glBindBuffer = void(APIENTRY*)(GLenum, GLuint);
using PFN_glBufferData = void(APIENTRY*)(GLenum, GLsizeiptr, const void*, GLenum);
using PFN_glBufferSubData = void(APIENTRY*)(GLenum, GLintptr, GLsizeiptr, const void*);
using PFN_glDeleteBuffers = void(APIENTRY*)(GLsizei, const GLuint*);
using PFN_glVertexAttribPointer = void(APIENTRY*)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
using PFN_glEnableVertexAttribArray = void(APIENTRY*)(GLuint);
using PFN_glVertexAttribDivisor = void(APIENTRY*)(GLuint, GLuint);
using PFN_glDrawArraysInstanced = void(APIENTRY*)(GLenum, GLint, GLsizei, GLsizei);
using PFN_glActiveTexture = void(APIENTRY*)(GLenum);
using PFN_glGenFramebuffers = void(APIENTRY*)(GLsizei, GLuint*);
using PFN_glBindFramebuffer = void(APIENTRY*)(GLenum, GLuint);
using PFN_glFramebufferTexture2D = void(APIENTRY*)(GLenum, GLenum, GLenum, GLuint, GLint);
using PFN_glDeleteFramebuffers = void(APIENTRY*)(GLsizei, const GLuint*);
using PFN_glCheckFramebufferStatus = GLenum(APIENTRY*)(GLenum);
using PFN_glDrawBuffers = void(APIENTRY*)(GLsizei, const GLenum*);
using PFN_glBlendFunc = void(APIENTRY*)(GLenum, GLenum);
using PFN_glGenerateMipmap = void(APIENTRY*)(GLenum);
using PFN_glTexImage2D = void(APIENTRY*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
using PFN_glTexParameteri = void(APIENTRY*)(GLenum, GLenum, GLint);

// inline-переменные C++17: определены в каждом TU, грузятся один раз
inline PFN_glCreateShader p_glCreateShader = nullptr;
inline PFN_glShaderSource p_glShaderSource = nullptr;
inline PFN_glCompileShader p_glCompileShader = nullptr;
inline PFN_glGetShaderiv p_glGetShaderiv = nullptr;
inline PFN_glGetShaderInfoLog p_glGetShaderInfoLog = nullptr;
inline PFN_glCreateProgram p_glCreateProgram = nullptr;
inline PFN_glAttachShader p_glAttachShader = nullptr;
inline PFN_glLinkProgram p_glLinkProgram = nullptr;
inline PFN_glGetProgramiv p_glGetProgramiv = nullptr;
inline PFN_glGetProgramInfoLog p_glGetProgramInfoLog = nullptr;
inline PFN_glUseProgram p_glUseProgram = nullptr;
inline PFN_glGetUniformLocation p_glGetUniformLocation = nullptr;
inline PFN_glUniform1i p_glUniform1i = nullptr;
inline PFN_glUniform1f p_glUniform1f = nullptr;
inline PFN_glUniform3f p_glUniform3f = nullptr;
inline PFN_glUniform4f p_glUniform4f = nullptr;
inline PFN_glUniformMatrix4fv p_glUniformMatrix4fv = nullptr;
inline PFN_glGenVertexArrays p_glGenVertexArrays = nullptr;
inline PFN_glBindVertexArray p_glBindVertexArray = nullptr;
inline PFN_glDeleteVertexArrays p_glDeleteVertexArrays = nullptr;
inline PFN_glGenBuffers p_glGenBuffers = nullptr;
inline PFN_glBindBuffer p_glBindBuffer = nullptr;
inline PFN_glBufferData p_glBufferData = nullptr;
inline PFN_glBufferSubData p_glBufferSubData = nullptr;
inline PFN_glDeleteBuffers p_glDeleteBuffers = nullptr;
inline PFN_glVertexAttribPointer p_glVertexAttribPointer = nullptr;
inline PFN_glEnableVertexAttribArray p_glEnableVertexAttribArray = nullptr;
inline PFN_glVertexAttribDivisor p_glVertexAttribDivisor = nullptr;
inline PFN_glDrawArraysInstanced p_glDrawArraysInstanced = nullptr;
inline PFN_glActiveTexture p_glActiveTexture = nullptr;
inline PFN_glGenFramebuffers p_glGenFramebuffers = nullptr;
inline PFN_glBindFramebuffer p_glBindFramebuffer = nullptr;
inline PFN_glFramebufferTexture2D p_glFramebufferTexture2D = nullptr;
inline PFN_glDeleteFramebuffers p_glDeleteFramebuffers = nullptr;
inline PFN_glCheckFramebufferStatus p_glCheckFramebufferStatus = nullptr;
inline PFN_glDrawBuffers p_glDrawBuffers = nullptr;
inline PFN_glBlendFunc p_glBlendFunc = nullptr;
inline PFN_glGenerateMipmap p_glGenerateMipmap = nullptr;
inline PFN_glTexImage2D p_glTexImage2D = nullptr;
inline PFN_glTexParameteri p_glTexParameteri = nullptr;

inline bool Load(void* (*getProc)(const char*)) {
#define L(var) var = (decltype(var))getProc(#var + 3); if (!var) return false; // "glXxx" -> "Xxx"? — ниже отдельные строки
#undef L
    auto get = [&](const char* name) { return getProc(name); };
    p_glCreateShader = (PFN_glCreateShader)get("glCreateShader");
    p_glShaderSource = (PFN_glShaderSource)get("glShaderSource");
    p_glCompileShader = (PFN_glCompileShader)get("glCompileShader");
    p_glGetShaderiv = (PFN_glGetShaderiv)get("glGetShaderiv");
    p_glGetShaderInfoLog = (PFN_glGetShaderInfoLog)get("glGetShaderInfoLog");
    p_glCreateProgram = (PFN_glCreateProgram)get("glCreateProgram");
    p_glAttachShader = (PFN_glAttachShader)get("glAttachShader");
    p_glLinkProgram = (PFN_glLinkProgram)get("glLinkProgram");
    p_glGetProgramiv = (PFN_glGetProgramiv)get("glGetProgramiv");
    p_glGetProgramInfoLog = (PFN_glGetProgramInfoLog)get("glGetProgramInfoLog");
    p_glUseProgram = (PFN_glUseProgram)get("glUseProgram");
    p_glGetUniformLocation = (PFN_glGetUniformLocation)get("glGetUniformLocation");
    p_glUniform1i = (PFN_glUniform1i)get("glUniform1i");
    p_glUniform1f = (PFN_glUniform1f)get("glUniform1f");
    p_glUniform3f = (PFN_glUniform3f)get("glUniform3f");
    p_glUniform4f = (PFN_glUniform4f)get("glUniform4f");
    p_glUniformMatrix4fv = (PFN_glUniformMatrix4fv)get("glUniformMatrix4fv");
    p_glGenVertexArrays = (PFN_glGenVertexArrays)get("glGenVertexArrays");
    p_glBindVertexArray = (PFN_glBindVertexArray)get("glBindVertexArray");
    p_glDeleteVertexArrays = (PFN_glDeleteVertexArrays)get("glDeleteVertexArrays");
    p_glGenBuffers = (PFN_glGenBuffers)get("glGenBuffers");
    p_glBindBuffer = (PFN_glBindBuffer)get("glBindBuffer");
    p_glBufferData = (PFN_glBufferData)get("glBufferData");
    p_glBufferSubData = (PFN_glBufferSubData)get("glBufferSubData");
    p_glDeleteBuffers = (PFN_glDeleteBuffers)get("glDeleteBuffers");
    p_glVertexAttribPointer = (PFN_glVertexAttribPointer)get("glVertexAttribPointer");
    p_glEnableVertexAttribArray = (PFN_glEnableVertexAttribArray)get("glEnableVertexAttribArray");
    p_glVertexAttribDivisor = (PFN_glVertexAttribDivisor)get("glVertexAttribDivisor");
    p_glDrawArraysInstanced = (PFN_glDrawArraysInstanced)get("glDrawArraysInstanced");
    p_glActiveTexture = (PFN_glActiveTexture)get("glActiveTexture");
    p_glGenFramebuffers = (PFN_glGenFramebuffers)get("glGenFramebuffers");
    p_glBindFramebuffer = (PFN_glBindFramebuffer)get("glBindFramebuffer");
    p_glFramebufferTexture2D = (PFN_glFramebufferTexture2D)get("glFramebufferTexture2D");
    p_glDeleteFramebuffers = (PFN_glDeleteFramebuffers)get("glDeleteFramebuffers");
    p_glCheckFramebufferStatus = (PFN_glCheckFramebufferStatus)get("glCheckFramebufferStatus");
    p_glDrawBuffers = (PFN_glDrawBuffers)get("glDrawBuffers");
    p_glBlendFunc = (PFN_glBlendFunc)get("glBlendFunc");
    p_glGenerateMipmap = (PFN_glGenerateMipmap)get("glGenerateMipmap");
    p_glTexImage2D = (PFN_glTexImage2D)get("glTexImage2D");
    p_glTexParameteri = (PFN_glTexParameteri)get("glTexParameteri");
    return p_glCreateShader && p_glGenVertexArrays && p_glGenFramebuffers && p_glDrawArraysInstanced && p_glUseProgram;
}

}} // namespace c18::glx
