#pragma once

#define GLM_ENABLE_EXPERIMENTAL

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <glm/gtx/vector_angle.hpp>

#include <Debugger.h>
#include <Shader.h>

class Camera
{
    private:
        // View and Projection
        glm::mat4 m_View = glm::mat4(1.0f);
        glm::mat4 m_Projection = glm::mat4(1.0f);

        // View matrix paramters
        glm::vec3 m_Position = glm::vec3(0.0f, 0.0f, 0.0f);
        glm::vec3 m_InitialPosition = glm::vec3(0.0f, 0.0f, 0.0f);
        glm::mat4 m_ModelRotation = glm::mat4(1.0f);  // rotation of the whole AL around the origin (left mouse button)
        glm::vec3 m_Orientation = glm::vec3(0.0f, 0.0f, -1.0f);
        glm::vec3 m_Up = glm::vec3(0.0f, 1.0f, 0.0f);

        // Projection matrix parameters
        float m_Fov = 45.0f;     // Field Of View Angle (degrees)
        float m_Near = 0.1f; 
        float m_Far = 100.0f;
        int m_Width;
        int m_Height;
        bool m_Orthographic = false;

        // Orthographic Projection parameters
        float m_Left = -1.0f;
        float m_Right = 1.0f;
        float m_Bottom = -1.0f; 
        float m_Top = 1.0f;
    public:
        // Prevent the camera from jumping around when first clicking left click
        double m_OldMouseX = 0.0;
        double m_OldMouseY = 0.0;
        double m_NewMouseX = 0.0;
        double m_NewMouseY = 0.0;
    public:
        Camera(int width, int height)
            : m_Width(width), m_Height(height) {};

        // Place the camera (it keeps looking towards -Z). The first position is the one that Reset() returns to
        void SetPosition(const glm::vec3& position);

        // Back to the position of the first load, and AL isn't rotated
        void Reset();

        // View changes: View = lookAt(...) * ModelRotation, so everything is done by updating the View Matrix only
        void RotateModel(float yawDegrees, float pitchDegrees);  // whole AL, around global Y / X (according to the view)
        void MoveSideways(float right, float up);                 // camera translation along its right / up directions
        void MoveForward(float distance);                         // camera translation along its view direction

        // Update Projection matrix for Perspective mode
        void SetPerspective(float fovDegrees, float nearPlane, float farPlane);

        // Update Projection matrix for Orthographic mode. The box shows the same area as the perspective
        // view at distance orthoDistance, so AL has a similar size when switching between the projections
        void SetOrthographic(float nearPlane, float farPlane, float orthoDistance = 10.0f);

        // Perspective <-> Orthographic
        void ToggleProjection();

        // Handle camera inputs (the window user pointer must be an AppContext, see Context.h)
        void EnableInputs(GLFWwindow* window);

        inline glm::vec3 GetPosition() const { return m_Position; }
        inline glm::vec3 GetOrientation() const { return m_Orientation; }
        inline bool IsOrthographic() const { return m_Orthographic; }
        inline float GetOrthoHeight() const { return m_Top - m_Bottom; }  // visible height in orthographic mode
        inline float GetFov() const { return m_Fov; }
        inline float GetNear() const { return m_Near; }
        inline float GetFar() const { return m_Far; }
        inline glm::mat4 GetViewMatrix() const { return m_View; }
        inline glm::mat4 GetProjectionMatrix() const { return m_Projection; }
    private:
        void UpdateView();
};
