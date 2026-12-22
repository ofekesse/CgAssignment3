#include <Camera.h>
#include <Context.h>

#include <algorithm>

void Camera::SetPosition(const glm::vec3& position)
{
    m_Position = position;
    m_InitialPosition = position;
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
}

void Camera::Reset()
{
    m_Position = m_InitialPosition;
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
}

void Camera::SetPerspective(float fovDegrees, float nearPlane, float farPlane)
{
    m_Fov = fovDegrees;
    m_Near = nearPlane;
    m_Far = farPlane;

    // Reset Projection and View matrices
    m_Projection = glm::perspective(glm::radians(fovDegrees), (float) m_Width / (float) m_Height, nearPlane, farPlane);
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
}

void Camera::SetOrthographic(float nearPlane, float farPlane)
{
    m_Near = nearPlane;
    m_Far = farPlane;

    // Rest Projection and View matrices
    m_Projection = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, nearPlane, farPlane);
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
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

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        std::cout << "MOUSE LEFT Click" << std::endl;
    }
    else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        std::cout << "MOUSE RIGHT Click" << std::endl;
    }
}

void CursorPosCallback(GLFWwindow* window, double currMouseX, double currMouseY)
{
    AppContext* ctx = (AppContext*) glfwGetWindowUserPointer(window);
    if (!ctx) {
        std::cout << "Warning: AppContext wasn't set as the Window User Pointer! CursorPosCallback is skipped" << std::endl;
        return;
    }
    Camera* camera = ctx->camera;

    camera->m_NewMouseX = camera->m_OldMouseX - currMouseX;
    camera->m_NewMouseY = camera->m_OldMouseY - currMouseY;
    camera->m_OldMouseX = currMouseX;
    camera->m_OldMouseY = currMouseY;

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        std::cout << "MOUSE LEFT Motion" << std::endl;
    }
    else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        std::cout << "MOUSE RIGHT Motion" << std::endl;
    }
}

void ScrollCallback(GLFWwindow* window, double scrollOffsetX, double scrollOffsetY)
{
    AppContext* ctx = (AppContext*) glfwGetWindowUserPointer(window);
    if (!ctx) {
        std::cout << "Warning: AppContext wasn't set as the Window User Pointer! ScrollCallback is skipped" << std::endl;
        return;
    }

    std::cout << "SCROLL Motion" << std::endl;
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