#pragma once
#include "../platform/GL.h"
#include <GLFW/glfw3.h>
#include <string>
#include <cstdio>

namespace c18 {

class Window {
public:
    GLFWwindow* handle = nullptr;
    int width = 1280, height = 720;

    bool Init(int w, int h, const char* title) {
        width = w; height = h;
        if (!glfwInit()) return false;
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        handle = glfwCreateWindow(w, h, title, nullptr, nullptr);
        if (!handle) { glfwTerminate(); return false; }
        glfwMakeContextCurrent(handle);
        glfwSwapInterval(1);
        if (!glx::Load((void*(*)(const char*))glfwGetProcAddress)) return false;
        return true;
    }

    bool ShouldClose() const { return glfwWindowShouldClose(handle) != 0; }
    void Poll() { glfwPollEvents(); }
    void Swap() { glfwSwapBuffers(handle); }
    double Time() const { return glfwGetTime(); }
    bool Key(int key) const { return glfwGetKey(handle, key) == GLFW_PRESS; }
    double MouseX() const { double x = 0, y = 0; glfwGetCursorPos(handle, &x, &y); return x; }
    void SetTitle(const std::string& t) { glfwSetWindowTitle(handle, t.c_str()); }
    void Shutdown() { if (handle) glfwDestroyWindow(handle); glfwTerminate(); }
};

} // namespace c18
