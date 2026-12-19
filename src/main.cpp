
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
#include "headers/camera.h"
#include "headers/model.h"
#include "headers/cube.h"
#include "headers/pyramid.h"
#include "headers/skybox.h"
#include "headers/chunkmanager.h"

static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

// Camera
Camera camera;

static float FoV = 45.0f;
static float zNear = 100.0f;
static float zFar = 10000.0f;

// Lighting
glm::vec3 lightIntensity(5e6f, 5e6f, 5e6f);
glm::vec3 lightPosition(-275.0f, 500.0f, 800.0f);

// Animation
static bool playAnimation = true;
static float playbackSpeed = 2.0f;

int year = 0;

const int ERA_COUNT = 3;

const std::string eras[ERA_COUNT] = {
    "Iron Age",
    "Medieval",
    "Modern"
};

int calculateYear(glm::vec3 position) {
    int calculatedYear =  (int) (position.z / 1600);
    if (calculatedYear < 0) return 0;
    if (calculatedYear >= ERA_COUNT) return ERA_COUNT-1;
    return calculatedYear;
}

Model apartment;
Model church;
Model dolmen;
Model house;
Model ringfort;
Model roundhouse;
Model roundtower;
Model grass;

void loadAssets() {
    grass.initialize(
        "../src/mode/grass/scene.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );
    apartment.initialize(
        "../src/model/apartment/scene.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );
    church.initialize(
        "../src/model/church2/church.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );
    dolmen.initialize(
        "../src/model/dolmen/dolmen.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );
    house.initialize(
        "../src/model/house/scene.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );
    ringfort.initialize(
        "../src/model/ringfort/ringfort.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );
    roundtower.initialize(
        "../src/model/roundtower/scene.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );
    roundhouse.initialize(
        "../src/model/roundhouse/scene.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );
}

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

    // Create window
    window = glfwCreateWindow(
        windowWidth,
        windowHeight,
        "Lab 4",
        NULL,
        NULL
    );

    if (window == NULL)
    {
        std::cerr << "Failed to open a GLFW window." << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Load OpenGL functions
    int version = gladLoadGL(glfwGetProcAddress);

    if (version == 0)
    {
        std::cerr << "Failed to initialize OpenGL context." << std::endl;
        glfwTerminate();
        return -1;
    }

    // OpenGL settings
    glClearColor(0.2f, 0.2f, 0.25f, 0.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // Initialise character
    MyBot bot;
    bot.initialize("../src/model/horse/horse.gltf");

    // Camera and projection setup
    glm::mat4 viewMatrix, projectionMatrix;

    projectionMatrix = glm::perspective(
        glm::radians(FoV),
        (float)windowWidth / windowHeight,
        zNear,
        zFar
    );

    // Time tracking
    double lastTime = glfwGetTime();

    float time = 0.0f;
    float fTime = 0.0f;
    unsigned long frames = 0;

    Model ringfort;
    Model dolmen;
    Cube cube;
    Pyramid pyramid;

    pyramid.initialize(glm::vec3(100.0f, 100.0f, 500.0f), glm::vec3(50.0f, 50.0f, 50.0f), "../src/textures/thatch.jpeg");
    cube.initialize(glm::vec3(100.0f, 100.0f, 100.0f), glm::vec3(50.0f, 50.0f, 50.0f), "../src/textures/thatch.jpeg");

    dolmen.initialize(
        "../src/model/dolmen/dolmen.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );

    ringfort.initialize(
        "../src/model/house/scene.gltf",
        "../src/shader/model.vert",
        "../src/shader/model.frag"
    );

    glm::mat4 modelMatrix = glm::mat4(1.0f);

    modelMatrix = glm::rotate(
        modelMatrix,
        glm::radians(-90.0f),
        glm::vec3(1.0f, 0.0f, 0.0f)
    );

    modelMatrix = glm::translate(
        modelMatrix,
        glm::vec3(0.0f, 0.0f, -10.0f)
    );

    glm::mat4 ringfortMatrix = glm::mat4(1.0f);

    ringfortMatrix = glm::rotate(
        ringfortMatrix,
        glm::radians(-90.0f),
        glm::vec3(1.0f, 0.0f, 0.0f)
    );

    ringfortMatrix = glm::translate(
        ringfortMatrix,
        glm::vec3(0.0f, 0.0f, -30.0f)
    );
    ringfortMatrix = glm::scale(
        ringfortMatrix,
        glm::vec3(0.05f, 0.05f, 0.05f)
    );
    

    SkyBox skybox;
    skybox.initialize(camera.getPosition(), glm::vec3(800, 800, 800));

    ChunkManager chunkManager;

    loadAssets();
    // Main loop
    while (!glfwWindowShouldClose(window))
    {
        // Calculate delta time
        double currentTime = glfwGetTime();
        float deltaTime = float(currentTime - lastTime);
        lastTime = currentTime;

        float cameraSpeed = 5.0f * 60.0f * deltaTime;
        float rotationSpeed = 2.0f * 60.0f * deltaTime;
        
        // Camera movement
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            camera.moveForward(cameraSpeed);

        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            camera.moveForward(-cameraSpeed);
        
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            camera.moveRight(-cameraSpeed);

        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            camera.moveRight(cameraSpeed);

        // Camera rotation
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
            camera.rotate(-rotationSpeed, 0.0f);

        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            camera.rotate(rotationSpeed, 0.0f);

        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
            camera.rotate(0.0f, rotationSpeed);

        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
            camera.rotate(0.0f, -rotationSpeed);

        // Animation controls
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
            playAnimation = !playAnimation;

        // Exit
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GL_TRUE);

        // Update animation
        if (playAnimation)
        {
            time += deltaTime * playbackSpeed;
            bot.update(time);
        }

        // Rendering
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        viewMatrix = camera.getViewMatrix();

        glm::mat4 vp = projectionMatrix * viewMatrix;

        glm::mat4 grassMatrix = glm::mat4(1.0f);
        grassMatrix = glm::rotate(
            grassMatrix,
            glm::radians(-90.0f),
            glm::vec3(1.0f, 0.0f, 0.0f)
        );
        grassMatrix = glm::translate(
            grassMatrix,
            glm::vec3(camera.getPosition().x,camera.getPosition().y-200, camera.getPosition().z )
        );
        grassMatrix = glm::scale(
            grassMatrix,
            glm::vec3(1.0f, 1.0f, 1.0f)
        );
        
        grass.render(vp, grassMatrix, lightPosition, lightIntensity);

        year = calculateYear(camera.getPosition());

        skybox.updatePosition(camera.getPosition());
        skybox.render(vp);

        glm::mat4 horseModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 0.0f))
                     * glm::scale(glm::mat4(1.0f), glm::vec3(100.0f)); 
        bot.render(vp, horseModel);
        /*dolmen.render(
            vp,
            modelMatrix,
            lightPosition,
            lightIntensity
        );*/
        ringfort.render(
            vp,
            ringfortMatrix,
            lightPosition,
            lightIntensity
        );
        /*cube.render(vp);
        pyramid.render(vp);*/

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
                   << fps
                   << " | Era: "
                   << eras[year]
                   << " | Position: "
                   << camera.getPosition().x << " "
                   << camera.getPosition().y << " "
                   << camera.getPosition().z << " ";

            glfwSetWindowTitle(window, stream.str().c_str());
        }

        Chunk cameraChunk = chunkManager.getCameraChunk(camera.getPosition());
        std::vector<Chunk> nearbyCamera = chunkManager.getChunksNearCamera(camera.getPosition());
        for (auto i : nearbyCamera) {
            if (i.x != 0) {
                chunkManager.renderChunk(i, vp);
            }
        }
        // Swap buffers and process events
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Clean up
    bot.cleanup();
    glfwTerminate();

    return 0;
}
