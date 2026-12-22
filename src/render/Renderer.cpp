#include "Renderer.h"
#include "../core/Log.h"
#include <cstdio>
#include <cstring>

namespace c18 {

static const char* kSceneVS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec3 iPos;
layout(location=3) in vec3 iHalf;
layout(location=4) in float iYaw;
layout(location=5) in vec3 iColor;
uniform mat4 uViewProj;
uniform mat4 uLightVP;
uniform vec3 uCamPos;
uniform float uFogStart;
uniform float uFogEnd;
out vec3 vColor;
out vec3 vNormal;
out float vFog;
out vec4 vShadowPos;
out vec3 vWorld;
void main() {
    vec3 p = aPos * iHalf;
    float c = cos(iYaw), s = sin(iYaw);
    vec3 r = vec3(c * p.x + s * p.z, p.y, -s * p.x + c * p.z);
    vec3 n = normalize(vec3(c * aNormal.x + s * aNormal.z, aNormal.y, -s * aNormal.x + c * aNormal.z));
    vec3 w = iPos + r;
    vWorld = w;
    vColor = iColor;
    vNormal = n;
    vShadowPos = uLightVP * vec4(w, 1.0);
    vec4 vp = uViewProj * vec4(w, 1.0);
    vFog = clamp((length(vp.xyz) - uFogStart) / max(0.001, uFogEnd - uFogStart), 0.0, 1.0);
    gl_Position = vp;
}
)GLSL";

static const char* kSceneFS = R"GLSL(
#version 330 core
in vec3 vColor;
in vec3 vNormal;
in float vFog;
in vec4 vShadowPos;
in vec3 vWorld;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uAmbient;
uniform vec3 uFogColor;
uniform sampler2D uShadowMap;
uniform float uUseShadow;
out vec4 FragColor;
void main() {
    float shadow = 1.0;
    if (uUseShadow > 0.5) {
        vec3 p = vShadowPos.xyz / vShadowPos.w * 0.5 + 0.5;
        if (p.x > 0.0 && p.x < 1.0 && p.y > 0.0 && p.y < 1.0 && p.z < 1.0) {
            float d = texture(uShadowMap, p.xy).r;
            shadow = (p.z - 0.003 <= d) ? 1.0 : 0.45;
        }
    }
    float ndl = max(dot(normalize(vNormal), normalize(uSunDir)), 0.0);
    vec3 lit = vColor * (uAmbient + uSunColor * ndl * shadow);
    FragColor = vec4(mix(lit, uFogColor, vFog), 1.0);
}
)GLSL";

static const char* kDepthVS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=2) in vec3 iPos;
layout(location=3) in vec3 iHalf;
layout(location=4) in float iYaw;
uniform mat4 uLightVP;
void main() {
    vec3 p = aPos * iHalf;
    float c = cos(iYaw), s = sin(iYaw);
    vec3 r = vec3(c * p.x + s * p.z, p.y, -s * p.x + c * p.z);
    gl_Position = uLightVP * vec4(iPos + r, 1.0);
}
)GLSL";

static const char* kDepthFS = R"GLSL(
#version 330 core
void main() {}
)GLSL";

// Куб: 36 вершин (позиция + нормаль)
static const float kCube[] = {
    // +X
     1,-1,-1, 1,0,0,   1, 1,-1, 1,0,0,   1, 1, 1, 1,0,0,
     1,-1,-1, 1,0,0,   1, 1, 1, 1,0,0,   1,-1, 1, 1,0,0,
    // -X
    -1,-1, 1,-1,0,0,  -1, 1, 1,-1,0,0,  -1, 1,-1,-1,0,0,
    -1,-1, 1,-1,0,0,  -1, 1,-1,-1,0,0,  -1,-1,-1,-1,0,0,
    // +Y
    -1, 1,-1, 0,1,0,   1, 1,-1, 0,1,0,   1, 1, 1, 0,1,0,
    -1, 1,-1, 0,1,0,   1, 1, 1, 0,1,0,  -1, 1, 1, 0,1,0,
    // -Y
    -1,-1, 1, 0,-1,0,  1,-1, 1, 0,-1,0,  1,-1,-1, 0,-1,0,
    -1,-1, 1, 0,-1,0,  1,-1,-1, 0,-1,0, -1,-1,-1, 0,-1,0,
    // +Z
    -1,-1, 1, 0,0,1,   1,-1, 1, 0,0,1,   1, 1, 1, 0,0,1,
    -1,-1, 1, 0,0,1,   1, 1, 1, 0,0,1,  -1, 1, 1, 0,0,1,
    // -Z
     1,-1,-1, 0,0,-1, -1,-1,-1, 0,0,-1, -1, 1,-1, 0,0,-1,
     1,-1,-1, 0,0,-1, -1, 1,-1, 0,0,-1,  1, 1,-1, 0,0,-1
};

unsigned int Renderer::Compile(GLenum type, const char* src) {
    GLuint sh = glx::p_glCreateShader(type);
    glx::p_glShaderSource(sh, 1, &src, nullptr);
    glx::p_glCompileShader(sh);
    GLint ok = 0;
    glx::p_glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = { 0 };
        glx::p_glGetShaderInfoLog(sh, sizeof(log) - 1, nullptr, log);
        LogMsg("shader compile error: %s", log);
    }
    return sh;
}

unsigned int Renderer::Link(const char* vs, const char* fs) {
    GLuint v = Compile(GL_VERTEX_SHADER, vs);
    GLuint f = Compile(GL_FRAGMENT_SHADER, fs);
    GLuint p = glx::p_glCreateProgram();
    glx::p_glAttachShader(p, v);
    glx::p_glAttachShader(p, f);
    glx::p_glLinkProgram(p);
    GLint ok = 0;
    glx::p_glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = { 0 };
        glx::p_glGetProgramInfoLog(p, sizeof(log) - 1, nullptr, log);
        LogMsg("program link error: %s", log);
    }
    return p;
}

bool Renderer::Init(int shadowSize) {
    shadowSize_ = shadowSize > 0 ? shadowSize : 1024;
    progScene_ = Link(kSceneVS, kSceneFS);
    progDepth_ = Link(kDepthVS, kDepthFS);
    if (!progScene_ || !progDepth_) return false;

    glx::p_glGenVertexArrays(1, &vaoEmpty_);
    glx::p_glGenVertexArrays(1, &vaoCube_);
    glx::p_glBindVertexArray(vaoCube_);

    glx::p_glGenBuffers(1, &vboCube_);
    glx::p_glBindBuffer(GL_ARRAY_BUFFER, vboCube_);
    glx::p_glBufferData(GL_ARRAY_BUFFER, sizeof(kCube), kCube, GL_STATIC_DRAW);

    const GLsizei stride = 6 * sizeof(float);
    glx::p_glEnableVertexAttribArray(0);
    glx::p_glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glx::p_glEnableVertexAttribArray(1);
    glx::p_glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));

    glx::p_glGenBuffers(1, &vboInst_);
    glx::p_glBindBuffer(GL_ARRAY_BUFFER, vboInst_);
    glx::p_glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    // 10 float: pos(3) half(3) yaw(1) color(3)
    const GLsizei istride = 10 * sizeof(float);
    glx::p_glEnableVertexAttribArray(2);
    glx::p_glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, istride, (void*)0);
    glx::p_glVertexAttribDivisor(2, 1);
    glx::p_glEnableVertexAttribArray(3);
    glx::p_glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, istride, (void*)(3 * sizeof(float)));
    glx::p_glVertexAttribDivisor(3, 1);
    glx::p_glEnableVertexAttribArray(4);
    glx::p_glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, istride, (void*)(6 * sizeof(float)));
    glx::p_glVertexAttribDivisor(4, 1);
    glx::p_glEnableVertexAttribArray(5);
    glx::p_glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, istride, (void*)(7 * sizeof(float)));
    glx::p_glVertexAttribDivisor(5, 1);

    glx::p_glBindVertexArray(0);

    // Теневой FBO
    glx::p_glGenFramebuffers(1, &fbo_);
    glx::p_glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glGenTextures(1, &texDepth_);
    glBindTexture(GL_TEXTURE_2D, texDepth_);
    glx::p_glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowSize_, shadowSize_, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glx::p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glx::p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glx::p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glx::p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glx::p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texDepth_, 0);
    GLenum db = 0;
    glx::p_glDrawBuffers(1, &db);
    GLenum st = glx::p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glx::p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (st != GL_FRAMEBUFFER_COMPLETE) LogMsg("FBO неполный: 0x%x", (unsigned)st);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    LogMsg("Renderer готов: %d инстансов в буфере, теневой FBO %dx%d", 0, shadowSize_, shadowSize_);
    return true;
}

void Renderer::Shutdown() {
    if (vboCube_) glx::p_glDeleteBuffers(1, &vboCube_);
    if (vboInst_) glx::p_glDeleteBuffers(1, &vboInst_);
    if (vaoCube_) glx::p_glDeleteVertexArrays(1, &vaoCube_);
    if (vaoEmpty_) glx::p_glDeleteVertexArrays(1, &vaoEmpty_);
    if (texDepth_) glDeleteTextures(1, &texDepth_);
    if (fbo_) glx::p_glDeleteFramebuffers(1, &fbo_);
}

static void UploadInstances(unsigned int vbo, const std::vector<Instance>& list) {
    static std::vector<float> buf;
    buf.clear();
    buf.reserve(list.size() * 10);
    for (const Instance& i : list) {
        buf.push_back(i.x); buf.push_back(i.y); buf.push_back(i.z);
        buf.push_back(i.hx); buf.push_back(i.hy); buf.push_back(i.hz);
        buf.push_back(i.yaw);
        buf.push_back(i.r); buf.push_back(i.g); buf.push_back(i.b);
    }
    glx::p_glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glx::p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(buf.size() * sizeof(float)), buf.data(), GL_DYNAMIC_DRAW);
}

void Renderer::Render(const Camera& cam, const std::vector<Instance>& list, const Env& env) {
    drawCalls_ = 0; instanceCount_ = (int)list.size(); triangles_ = 0;
    if (list.empty()) return;

    float aspect = 16.f / 9.f;
    {
        GLint vp[4] = { 0, 0, 1280, 720 };
        glGetIntegerv(GL_VIEWPORT, vp);
        if (vp[3] > 0) aspect = float(vp[2]) / float(vp[3]);
    }

    Mat4 lightVP;
    bool shadows = env.shadows && shadowSize_ > 0;
    {
        Vec3 dir = Norm(env.sunDir);
        Vec3 center{ cam.target.x, 0.0f, cam.target.z };
        Vec3 eye = center - dir * 120.f;
        Mat4 lv = Mat4::LookAt(eye, center, Vec3(0, 1, 0));
        Mat4 lp = Mat4::Ortho(-70, 70, -70, 70, 1.f, 400.f);
        lightVP = Mat4::Mul(lp, lv);
    }

    UploadInstances(vboInst_, list);

    if (shadows) {
        glx::p_glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
        glViewport(0, 0, shadowSize_, shadowSize_);
        glClear(GL_DEPTH_BUFFER_BIT);
        glCullFace(GL_FRONT);
        glx::p_glUseProgram(progDepth_);
        GLint loc = glx::p_glGetUniformLocation(progDepth_, "uLightVP");
        glx::p_glUniformMatrix4fv(loc, 1, GL_FALSE, lightVP.m);
        glx::p_glBindVertexArray(vaoCube_);
        glx::p_glDrawArraysInstanced(GL_TRIANGLES, 0, 36, (GLsizei)list.size());
        drawCalls_++; triangles_ += (int)list.size() * 12;
        glCullFace(GL_BACK);
        glx::p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    {
        GLint vp[4] = { 0, 0, 1280, 720 };
        glGetIntegerv(GL_VIEWPORT, vp);
        glViewport(0, 0, vp[2], vp[3]);
    }
    glClearColor(env.fogColor.x, env.fogColor.y, env.fogColor.z, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    Mat4 proj = Mat4::Perspective(cam.fovDeg * 3.14159265f / 180.f, aspect, cam.nearZ, cam.farZ);
    Mat4 view = Mat4::LookAt(cam.pos, cam.target, Vec3(0, 1, 0));
    Mat4 vp = Mat4::Mul(proj, view);

    glx::p_glUseProgram(progScene_);
    glx::p_glUniformMatrix4fv(glx::p_glGetUniformLocation(progScene_, "uViewProj"), 1, GL_FALSE, vp.m);
    glx::p_glUniformMatrix4fv(glx::p_glGetUniformLocation(progScene_, "uLightVP"), 1, GL_FALSE, lightVP.m);
    glx::p_glUniform3f(glx::p_glGetUniformLocation(progScene_, "uCamPos"), cam.pos.x, cam.pos.y, cam.pos.z);
    glx::p_glUniform1f(glx::p_glGetUniformLocation(progScene_, "uFogStart"), env.fogStart);
    glx::p_glUniform1f(glx::p_glGetUniformLocation(progScene_, "uFogEnd"), env.fogEnd);
    glx::p_glUniform3f(glx::p_glGetUniformLocation(progScene_, "uSunDir"), env.sunDir.x, env.sunDir.y, env.sunDir.z);
    glx::p_glUniform3f(glx::p_glGetUniformLocation(progScene_, "uSunColor"), env.sunColor.x, env.sunColor.y, env.sunColor.z);
    glx::p_glUniform3f(glx::p_glGetUniformLocation(progScene_, "uAmbient"), env.ambient.x, env.ambient.y, env.ambient.z);
    glx::p_glUniform3f(glx::p_glGetUniformLocation(progScene_, "uFogColor"), env.fogColor.x, env.fogColor.y, env.fogColor.z);
    glx::p_glUniform1f(glx::p_glGetUniformLocation(progScene_, "uUseShadow"), shadows ? 1.f : 0.f);
    glx::p_glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texDepth_);
    glx::p_glUniform1i(glx::p_glGetUniformLocation(progScene_, "uShadowMap"), 0);

    glx::p_glBindVertexArray(vaoCube_);
    glx::p_glDrawArraysInstanced(GL_TRIANGLES, 0, 36, (GLsizei)list.size());
    drawCalls_++; triangles_ += (int)list.size() * 12;
    glx::p_glBindVertexArray(0);
}

} // namespace c18
