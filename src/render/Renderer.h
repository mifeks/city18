#pragma once
#include "../core/Math.h"
#include "../platform/GL.h"
#include <vector>

namespace c18 {

struct Instance {
    float x = 0, y = 0, z = 0;
    float hx = 0.5f, hy = 0.5f, hz = 0.5f;
    float yaw = 0;
    float r = 1, g = 1, b = 1;
};

struct Camera {
    Vec3 pos{ 0, 8, -12 };
    Vec3 target{ 0, 1, 0 };
    float fovDeg = 60.f;
    float nearZ = 0.15f, farZ = 400.f;
};

struct Env {
    Vec3 sunDir{ 0.45f, 0.8f, 0.35f };
    Vec3 sunColor{ 1.0f, 0.95f, 0.85f };
    Vec3 ambient{ 0.35f, 0.38f, 0.45f };
    Vec3 fogColor{ 0.55f, 0.62f, 0.72f };
    float fogStart = 60.f, fogEnd = 220.f;
    bool shadows = true;
};

class Renderer {
public:
    bool Init(int shadowSize);
    void Shutdown();
    void Render(const Camera& cam, const std::vector<Instance>& list, const Env& env);

    int DrawCalls() const { return drawCalls_; }
    int InstanceCount() const { return instanceCount_; }
    int Triangles() const { return triangles_; }

private:
    unsigned int progScene_ = 0, progDepth_ = 0;
    unsigned int vaoCube_ = 0, vboCube_ = 0, vboInst_ = 0;
    unsigned int vaoEmpty_ = 0;
    unsigned int fbo_ = 0, texDepth_ = 0;
    int shadowSize_ = 1024;
    int drawCalls_ = 0, instanceCount_ = 0, triangles_ = 0;

    unsigned int Compile(GLenum type, const char* src);
    unsigned int Link(const char* vs, const char* fs);
};

} // namespace c18
