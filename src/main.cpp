#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <Debugger.h>
#include <VertexBuffer.h>
#include <VertexBufferLayout.h>
#include <IndexBuffer.h>
#include <VertexArray.h>
#include <Shader.h>
#include <Texture.h>
#include <Camera.h>
#include <Mesh.h>
#include <ALRig.h>
#include <Context.h>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

/* Window size */
const unsigned int width = 800;
const unsigned int height = 800;
const float FOVdegree = 45.0f;  // Field Of View Angle
// Named nearPlane/farPlane because <windows.h> defines "near" and "far" as macros
const float nearPlane = 0.1f;
const float farPlane = 100.0f;

/* Path to the folder that contains the mesh files (.ply) to load.
   The default path is relative to the "bin" folder: place the mesh files in "src/res/meshes/parts",
   and they are copied to "bin/res/meshes/parts" when compiling.
   A full path works as well, for example: "C:/Users/me/Downloads/parts" (use "/" and not "\" in the path).
   While the folder doesn't exist (or the path is empty), the default shape is rendered instead */
const std::string meshesFolder = "res/meshes/parts";

/* Initial camera position: AL is about 6 units tall, stands with Y up and faces +Z */
const glm::vec3 cameraPosition = glm::vec3(0.0f, -0.35f, 10.0f);

int main(int argc, char* argv[])
{
    GLFWwindow* window;

    /* Initialize the library */
    if (!glfwInit())
    {
        return -1;
    }
    
    /* Set OpenGL to Version 3.3.0 */
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    /* Create a windowed mode window and its OpenGL context */
    window = glfwCreateWindow(width, height, "AL", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    /* Load GLAD so it configures OpenGL */
    if (!gladLoadGL())
    {
        std::cout << "Error: failed to load OpenGL functions with GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }

    /* Control frame rate */
    glfwSwapInterval(1);

    /* Print OpenGL version after completing initialization */
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;

    /* Set scope so that on widow close the destructors will be called automatically */
    {
        /* Load AL's parts (each mesh has its own VAO, VBO and EBO) and build the rig: hierarchy + pivots */
        ALRig rig;
        try
        {
            rig.Load(meshesFolder);
        }
        catch (const std::exception& e)
        {
            std::cout << "Error: " << e.what() << std::endl;
            glfwTerminate();
            return -1;
        }

        /* Create texture */
        Texture texture("res/textures/white.png");
        texture.Bind();
         
        /* Create shaders */
        Shader shader("res/shaders/basic.shader");
        shader.Bind();

        /* Unbind to prevent accidentally modifying it */
        shader.Unbind();

        /* Enables the Depth Buffer */
    	GLCall(glEnable(GL_DEPTH_TEST));

        /* Create camera */
        Camera camera(width, height);
        camera.SetPosition(cameraPosition);
        camera.SetPerspective(FOVdegree, nearPlane, farPlane);

        /* The callbacks get everything they need through the Window User Pointer (instead of only the camera) */
        AppContext context;
        context.camera = &camera;
        context.rig = &rig;
        context.shader = &shader;
        context.width = width;
        context.height = height;
        glfwSetWindowUserPointer(window, &context);
        camera.EnableInputs(window);

        /* Loop until the user closes the window */
        while (!glfwWindowShouldClose(window))
        {
            /* Set white background color */
            GLCall(glClearColor(1.0f, 1.0f, 1.0f, 1.0f));

            /* Render here */
            GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

            /* View and Projection matrices */
            glm::mat4 view = camera.GetViewMatrix();
            glm::mat4 proj = camera.GetProjectionMatrix();

            /* Model matrix of every part: parents are computed before their children */
            rig.UpdateGlobals();

            /* Draw all the parts with their wireframes (AL's parts are already in place: no initial translation or scale) */
            shader.Bind();
            rig.Draw(shader, view, proj);

            /* Swap front and back buffers */
            glfwSwapBuffers(window);

            /* Poll for and process events */
            glfwPollEvents();
        }
    }

    glfwTerminate();
    return 0;
}