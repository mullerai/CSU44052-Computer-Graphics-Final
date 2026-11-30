
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>

#include <vector>
#include <iostream>
#include <iomanip>
#include <sstream>

#include "headers/bot.h"

static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);

// Camera
static glm::vec3 eye_center(0.0f, 100.0f, 400.0f);
static glm::vec3 lookat(0.0f, 0.0f, 1.0f);
static glm::vec3 up(0.0f, 1.0f, 0.0f);
static float FoV = 45.0f;
static float zNear = 100.0f;
static float zFar = 1500.0f;

// Lighting
glm::vec3 lightIntensity(5e6f, 5e6f, 5e6f);
glm::vec3 lightPosition(-275.0f, 500.0f, 800.0f);

// Animation
static bool playAnimation = true;
static float playbackSpeed = 2.0f;

int main(void)
{
    // Initialise GLFW
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW." << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Open a window and create its OpenGL context
    window = glfwCreateWindow(windowWidth, windowHeight, "Lab 4", NULL, NULL);

    if (window == NULL)
    {
        std::cerr << "Failed to open a GLFW window." << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Ensure we can capture the escape key being pressed below
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
    glfwSetKeyCallback(window, key_callback);

    // Load OpenGL functions
    int version = gladLoadGL(glfwGetProcAddress);

    if (version == 0)
    {
        std::cerr << "Failed to initialize OpenGL context." << std::endl;
        glfwTerminate();
        return -1;
    }

    // Background
    glClearColor(0.2f, 0.2f, 0.25f, 0.0f);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // Our 3D character
    MyBot bot;
    bot.initialize();

    // Camera setup
    glm::mat4 viewMatrix, projectionMatrix;

    projectionMatrix = glm::perspective(
        glm::radians(FoV),
        (float)windowWidth / windowHeight,
        zNear,
        zFar
    );

    // Time and frame rate tracking
    static double lastTime = glfwGetTime();

    float time = 0.0f;
    float fTime = 0.0f;
    unsigned long frames = 0;

    // Main loop
    do
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Update states for animation
        double currentTime = glfwGetTime();
        float deltaTime = float(currentTime - lastTime);

        lastTime = currentTime;

        if (playAnimation)
        {
            time += deltaTime * playbackSpeed;
            bot.update(time);
        }

        // Rendering
        viewMatrix = glm::lookAt(eye_center, lookat, up);

        glm::mat4 vp = projectionMatrix * viewMatrix;

        bot.render(vp);

        // FPS tracking
        frames++;
        fTime += deltaTime;

        if (fTime > 2.0f)
        {
            float fps = frames / fTime;

            frames = 0;
            fTime = 0;

            std::stringstream stream;

            stream << std::fixed
                   << std::setprecision(2)
                   << "Lab 4 | Frames per second (FPS): "
                   << fps;

            glfwSetWindowTitle(window, stream.str().c_str());
        }

        // Swap buffers
        glfwSwapBuffers(window);
        glfwPollEvents();

    }
    while (!glfwWindowShouldClose(window));

    // Clean up
    bot.cleanup();

    // Close OpenGL window and terminate GLFW
    glfwTerminate();

    return 0;
}

static void key_callback(
    GLFWwindow *window,
    int key,
    int scancode,
    int action,
    int mode)
{
    if (key == GLFW_KEY_UP && action == GLFW_PRESS)
    {
        playbackSpeed += 1.0f;

        if (playbackSpeed > 10.0f)
            playbackSpeed = 10.0f;
    }

    if (key == GLFW_KEY_DOWN && action == GLFW_PRESS)
    {
        playbackSpeed -= 1.0f;

        if (playbackSpeed < 1.0f)
            playbackSpeed = 1.0f;
    }

    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
    {
        playAnimation = !playAnimation;
    }

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

	if (key == GLFW_KEY_W && action == GLFW_PRESS)
	{
		eye_center.z -= 10;
	}

	if (key == GLFW_KEY_S && action == GLFW_PRESS)
	{
		eye_center.z += 10;
	}
}
