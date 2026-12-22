#pragma once

#include <Camera.h>
#include <ALRig.h>
#include <Shader.h>

// Everything the GLFW callbacks need; set as the Window User Pointer (glfwSetWindowUserPointer)
struct AppContext
{
    Camera* camera = nullptr;
    ALRig* rig = nullptr;
    Shader* shader = nullptr;

    bool pickingMode = false;
    int pickedIndex = -1;        // index of the picked part, -1 = nothing picked (the background)
    float pickedDepth = 1.0f;    // Z-buffer value [0,1] at the picked pixel

    int width = 800;             // window size in screen coordinates
    int height = 800;
    double lastX = 0.0;          // previous cursor position
    double lastY = 0.0;
};
