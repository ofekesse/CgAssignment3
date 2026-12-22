#include <Camera.h>
#include <Context.h>

#include <algorithm>
#include <cmath>

void Camera::UpdateView()
{
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up) * m_ModelRotation;
}

void Camera::SetPosition(const glm::vec3& position)
{
    m_Position = position;
    m_InitialPosition = position;
    UpdateView();
}

void Camera::Reset()
{
    m_Position = m_InitialPosition;
    m_ModelRotation = glm::mat4(1.0f);
    UpdateView();
}

void Camera::RotateModel(float yawDegrees, float pitchDegrees)
{
    // The camera never rotates, so the view's axes are the global axes: horizontal movement rotates around Y,
    // vertical movement around X. The new rotation is applied after the previous ones.
    m_ModelRotation = glm::rotate(glm::mat4(1.0f), glm::radians(yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f))
                    * glm::rotate(glm::mat4(1.0f), glm::radians(pitchDegrees), glm::vec3(1.0f, 0.0f, 0.0f))
                    * m_ModelRotation;
    UpdateView();
}

void Camera::MoveSideways(float right, float up)
{
    glm::vec3 rightDirection = glm::normalize(glm::cross(m_Orientation, m_Up));
    m_Position += rightDirection * right + m_Up * up;
    UpdateView();
}

void Camera::MoveForward(float distance)
{
    m_Position += m_Orientation * distance;
    UpdateView();
}

void Camera::SetPerspective(float fovDegrees, float nearPlane, float farPlane)
{
    m_Fov = fovDegrees;
    m_Near = nearPlane;
    m_Far = farPlane;

    // Reset Projection and View matrices
    m_Projection = glm::perspective(glm::radians(fovDegrees), (float) m_Width / (float) m_Height, nearPlane, farPlane);
    UpdateView();
}

void Camera::SetOrthographic(float nearPlane, float farPlane)
{
    m_Near = nearPlane;
    m_Far = farPlane;

    // Rest Projection and View matrices
    m_Projection = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, nearPlane, farPlane);
    UpdateView();
}

/////////////////////
// Input Callbacks //
/////////////////////

void KeyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
{
    AppContext* ctx = (AppContext*) glfwGetWindowUserPointer(window);
    if (!ctx) {
        std::cout << "Warning: AppContext wasn't set as the Window User Pointer! KeyCallback is skipped" << std::endl;
        return;
    }
    ALRig& rig = *ctx->rig;

    if (action != GLFW_PRESS && action != GLFW_REPEAT)
    {
        return;
    }

    // Rotation keys also work while they are held (REPEAT).
    // A positive angle is counter-clockwise when looking from the positive side of the axis (glm::rotate)
    switch (key)
    {
        case GLFW_KEY_UP:    rig.RotateSelected(0, -rig.stepAngle); return;   // around X
        case GLFW_KEY_DOWN:  rig.RotateSelected(0,  rig.stepAngle); return;
        case GLFW_KEY_LEFT:  rig.RotateSelected(2,  rig.stepAngle); return;   // around Z
        case GLFW_KEY_RIGHT: rig.RotateSelected(2, -rig.stepAngle); return;
        case GLFW_KEY_I:     rig.RotateSelected(1,  rig.stepAngle); return;   // around Y (twist)
        case GLFW_KEY_O:     rig.RotateSelected(1, -rig.stepAngle); return;
        default: break;
    }

    // The remaining keys work on press only
    if (action != GLFW_PRESS)
    {
        return;
    }

    // Joint selection
    const char* joint = nullptr;
    switch (key)
    {
        case GLFW_KEY_H: joint = "face"; break;      // neck
        case GLFW_KEY_1: joint = "uparmL"; break;    // shoulders
        case GLFW_KEY_2: joint = "uparmR"; break;
        case GLFW_KEY_3: joint = "lowarmL"; break;   // elbows
        case GLFW_KEY_4: joint = "lowarmR"; break;
        case GLFW_KEY_5: joint = "handL"; break;     // wrists
        case GLFW_KEY_6: joint = "handR"; break;
        case GLFW_KEY_7: joint = "uplegL"; break;    // hips
        case GLFW_KEY_8: joint = "uplegR"; break;
        case GLFW_KEY_9: joint = "lowlegL"; break;   // knees
        case GLFW_KEY_0: joint = "lowlegR"; break;
        default: break;
    }
    if (joint)
    {
        rig.selected = rig.Find(joint);
        std::cout << "Selected joint: " << joint << std::endl;
        return;
    }

    switch (key)
    {
        case GLFW_KEY_Z:  // halve the rotation angle (minimum 5)
            rig.stepAngle = std::max(5.0f, rig.stepAngle / 2.0f);
            std::cout << "Step angle: " << rig.stepAngle << std::endl;
            break;
        case GLFW_KEY_A:  // double the rotation angle (maximum 80)
            rig.stepAngle = std::min(80.0f, rig.stepAngle * 2.0f);
            std::cout << "Step angle: " << rig.stepAngle << std::endl;
            break;
        case GLFW_KEY_W:  // local axes <-> world axes
            rig.worldAxes = !rig.worldAxes;
            std::cout << "Rotation axes: " << (rig.worldAxes ? "World" : "Local") << std::endl;
            break;
        case GLFW_KEY_R:  // back to the state of the first load
            rig.Reset();
            ctx->camera->Reset();
            std::cout << "Reset" << std::endl;
            break;
        default:
            break;
    }
}

namespace
{
    const float kRotateSpeed = 0.4f;   // degrees of rotation per pixel of mouse movement
    const float kScrollStep = 0.5f;    // distance of camera movement per scroll step
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    AppContext* ctx = (AppContext*) glfwGetWindowUserPointer(window);
    if (!ctx) {
        std::cout << "Warning: AppContext wasn't set as the Window User Pointer! MouseButtonCallback is skipped" << std::endl;
        return;
    }

    // Remember where the drag starts, so the first movement doesn't jump
    glfwGetCursorPos(window, &ctx->lastX, &ctx->lastY);
}

void CursorPosCallback(GLFWwindow* window, double currMouseX, double currMouseY)
{
    AppContext* ctx = (AppContext*) glfwGetWindowUserPointer(window);
    if (!ctx) {
        std::cout << "Warning: AppContext wasn't set as the Window User Pointer! CursorPosCallback is skipped" << std::endl;
        return;
    }

    double dx = currMouseX - ctx->lastX;
    double dy = currMouseY - ctx->lastY;   // positive when the mouse moves down
    ctx->lastX = currMouseX;
    ctx->lastY = currMouseY;

    Camera* camera = ctx->camera;

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        // Left to right -> rotate AL around the global Y axis, up to down -> around the global X axis
        camera->RotateModel((float) dx * kRotateSpeed, (float) dy * kRotateSpeed);
    }
    else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        // Move the camera up / down / left / right: AL follows the mouse.
        // Pixels are converted to world units at the distance of AL (the origin) from the camera
        float distance = glm::max(1.0f, glm::dot(-camera->GetPosition(), camera->GetOrientation()));
        float unitsPerPixel = 2.0f * distance * std::tan(glm::radians(camera->GetFov()) * 0.5f) / (float) ctx->height;
        camera->MoveSideways((float) -dx * unitsPerPixel, (float) dy * unitsPerPixel);
    }
}

void ScrollCallback(GLFWwindow* window, double scrollOffsetX, double scrollOffsetY)
{
    AppContext* ctx = (AppContext*) glfwGetWindowUserPointer(window);
    if (!ctx) {
        std::cout << "Warning: AppContext wasn't set as the Window User Pointer! ScrollCallback is skipped" << std::endl;
        return;
    }

    // Scroll up -> forward along the view direction (AL gets closer), scroll down -> backward
    ctx->camera->MoveForward((float) scrollOffsetY * kScrollStep);
}

void Camera::EnableInputs(GLFWwindow* window)
{
    // The window user pointer (an AppContext) is set by main, because the callbacks need more than the camera

    // Callbacks are passed without casts, so the compiler checks they match the signatures GLFW expects

    // Handle key inputs
    glfwSetKeyCallback(window, KeyCallback);

    // Handle cursor buttons
    glfwSetMouseButtonCallback(window, MouseButtonCallback);

    // Handle cursor position and inputs on motion
    glfwSetCursorPosCallback(window, CursorPosCallback);

    // Handle scroll inputs
    glfwSetScrollCallback(window, ScrollCallback);
}