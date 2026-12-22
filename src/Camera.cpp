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
    SetPerspective(m_Fov, m_Near, m_Far);  // the first load is the Perspective view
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
    m_Orthographic = false;

    // Reset Projection and View matrices
    m_Projection = glm::perspective(glm::radians(fovDegrees), (float) m_Width / (float) m_Height, nearPlane, farPlane);
    UpdateView();
}

void Camera::SetOrthographic(float nearPlane, float farPlane, float orthoDistance)
{
    m_Near = nearPlane;
    m_Far = farPlane;
    m_Orthographic = true;

    // Same visible area as the perspective view at distance orthoDistance
    float halfHeight = orthoDistance * std::tan(glm::radians(m_Fov) * 0.5f);
    float halfWidth = halfHeight * (float) m_Width / (float) m_Height;
    m_Left = -halfWidth;
    m_Right = halfWidth;
    m_Bottom = -halfHeight;
    m_Top = halfHeight;

    // Moving the camera forward / backward doesn't scale AL, but the parts that cross the Near or the Far plane are sliced
    m_Projection = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, nearPlane, farPlane);
    UpdateView();
}

void Camera::ToggleProjection()
{
    if (m_Orthographic)
    {
        SetPerspective(m_Fov, m_Near, m_Far);
    }
    else
    {
        SetOrthographic(m_Near, m_Far);
    }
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
            ctx->pickedIndex = -1;
            std::cout << "Reset" << std::endl;
            break;
        case GLFW_KEY_V:  // Perspective <-> Orthographic
            ctx->camera->ToggleProjection();
            std::cout << "Projection: " << (ctx->camera->IsOrthographic() ? "Orthographic" : "Perspective") << std::endl;
            break;
        case GLFW_KEY_L:  // rotation limits on / off
            rig.limitsOn = !rig.limitsOn;
            std::cout << "Rotation limits: " << (rig.limitsOn ? "ON" : "OFF") << std::endl;
            break;
        case GLFW_KEY_P:  // Picking Mode on / off
            ctx->pickingMode = !ctx->pickingMode;
            ctx->pickedIndex = -1;
            if (!ctx->pickingMode)
            {
                rig.ResetPicking();  // the picked parts return to their places
            }
            std::cout << "Picking Mode: " << (ctx->pickingMode ? "ON" : "OFF") << std::endl;
            break;
        default:
            break;
    }
}

namespace
{
    const float kRotateSpeed = 0.4f;   // degrees of rotation per pixel of mouse movement
    const float kScrollStep = 0.5f;    // distance of camera movement per scroll step

    // World units that one pixel covers in the camera plane of the picked point, from its Z-buffer value (depth in [0,1]):
    //   z = far + depth * (near - far)
    //   x_new = (dx * far) / (width * z) * near * 2 * tan(alpha)       (alpha = half of the field of view)
    //   y_new = (dy * far) / (height * z) * near * 2 * tan(alpha)
    float WorldUnitsPerPixel(const AppContext* ctx)
    {
        const Camera* camera = ctx->camera;
        if (camera->IsOrthographic())
        {
            // The camera plane has the same size at every depth
            return camera->GetOrthoHeight() / (float) ctx->height;
        }
        float z = camera->GetFar() + ctx->pickedDepth * (camera->GetNear() - camera->GetFar());
        float tanAlpha = std::tan(glm::radians(camera->GetFov()) * 0.5f);
        return (camera->GetFar() / ((float) ctx->height * z)) * camera->GetNear() * 2.0f * tanAlpha;
    }

    // Color picking pass: draws every part with its ID color in the back buffer and reads the color and the depth
    // under the cursor. The buffers are not swapped, so this pass is never visible.
    void PickPart(GLFWwindow* window, AppContext* ctx)
    {
        // Cursor position in pixels of the framebuffer (it can differ from the window size), Y from the bottom
        double cursorX, cursorY;
        glfwGetCursorPos(window, &cursorX, &cursorY);
        int fbWidth, fbHeight, winWidth, winHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        glfwGetWindowSize(window, &winWidth, &winHeight);
        int pixelX = (int) (cursorX * fbWidth / winWidth);
        int pixelY = fbHeight - 1 - (int) (cursorY * fbHeight / winHeight);

        ctx->rig->UpdateGlobals();

        // Clear with black: it is not the ID of any part (the IDs are index + 1)
        GLCall(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));
        GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

        ctx->shader->Bind();
        ctx->rig->DrawPicking(*ctx->shader, ctx->camera->GetViewMatrix(), ctx->camera->GetProjectionMatrix());

        GLCall(glFinish());
        GLCall(glPixelStorei(GL_PACK_ALIGNMENT, 1));
        GLCall(glReadBuffer(GL_BACK));

        unsigned char pixel[4] = { 0, 0, 0, 0 };
        float depth = 1.0f;
        GLCall(glReadPixels(pixelX, pixelY, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel));
        GLCall(glReadPixels(pixelX, pixelY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth));

        int shapeID = (int) (pixel[0] | (pixel[1] << 8) | (pixel[2] << 16)) - 1;  // -1 = background
        if (shapeID >= (int) ctx->rig->parts.size())
        {
            shapeID = -1;
        }
        ctx->pickedIndex = shapeID;
        ctx->pickedDepth = depth;
        if (shapeID >= 0)
        {
            std::cout << "Picked: " << ctx->rig->parts[shapeID].mesh->GetName() << std::endl;
        }
    }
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

    if (action == GLFW_PRESS)
    {
        if (ctx->pickingMode && (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT))
        {
            // pickedIndex is -1 when the background is pressed: AL / the camera are moved as usual
            PickPart(window, ctx);
        }
        else
        {
            ctx->pickedIndex = -1;
        }
    }
    else if (action == GLFW_RELEASE)
    {
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS &&
            glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) != GLFW_PRESS)
        {
            ctx->pickedIndex = -1;
        }
    }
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

    bool left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    bool right = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;

    if (ctx->pickingMode && ctx->pickedIndex >= 0 && (left || right))
    {
        // A part is picked: only it (and its children) change, the camera and the rest of AL stay
        ALRig* rig = ctx->rig;
        rig->UpdateGlobals();

        // View space -> world space (the rotation part of the View Matrix, inverted)
        glm::mat3 viewToWorld = glm::inverse(glm::mat3(camera->GetViewMatrix()));

        if (right)
        {
            // Translate in the camera plane, so the part stays under the mouse (Z-Buffer formula)
            float unitsPerPixel = WorldUnitsPerPixel(ctx);
            glm::vec3 viewDelta((float) dx * unitsPerPixel, (float) -dy * unitsPerPixel, 0.0f);
            rig->TranslatePicked(ctx->pickedIndex, viewToWorld * viewDelta);
        }
        else
        {
            // Rotate according to the current view: horizontal movement around the view's Y axis, vertical around its X axis
            glm::vec3 axisY = viewToWorld * glm::vec3(0.0f, 1.0f, 0.0f);
            glm::vec3 axisX = viewToWorld * glm::vec3(1.0f, 0.0f, 0.0f);
            if (dx != 0.0)
            {
                rig->RotatePicked(ctx->pickedIndex, axisY, (float) dx * kRotateSpeed);
            }
            if (dy != 0.0)
            {
                rig->UpdateGlobals();
                rig->RotatePicked(ctx->pickedIndex, axisX, (float) dy * kRotateSpeed);
            }
        }
        return;
    }

    if (left)
    {
        // Left to right -> rotate AL around the global Y axis, up to down -> around the global X axis
        camera->RotateModel((float) dx * kRotateSpeed, (float) dy * kRotateSpeed);
    }
    else if (right)
    {
        // Move the camera up / down / left / right: AL follows the mouse.
        // Pixels are converted to world units at the distance of AL (the origin) from the camera
        float distance = glm::max(1.0f, glm::dot(-camera->GetPosition(), camera->GetOrientation()));
        float unitsPerPixel = camera->IsOrthographic()
            ? camera->GetOrthoHeight() / (float) ctx->height
            : 2.0f * distance * std::tan(glm::radians(camera->GetFov()) * 0.5f) / (float) ctx->height;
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