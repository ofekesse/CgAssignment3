#pragma once

#include <Camera.h>
#include <ALRig.h>

// Everything the GLFW callbacks need; set as the Window User Pointer (glfwSetWindowUserPointer)
struct AppContext
{
    Camera* camera = nullptr;
    ALRig* rig = nullptr;

    int width = 800;             // window size in screen coordinates
    int height = 800;
    double lastX = 0.0;          // previous cursor position
    double lastY = 0.0;
};
