#pragma once

#include <Camera.h>
#include <ALRig.h>

// Everything the GLFW callbacks need; set as the Window User Pointer (glfwSetWindowUserPointer)
struct AppContext
{
    Camera* camera = nullptr;
    ALRig* rig = nullptr;
};
