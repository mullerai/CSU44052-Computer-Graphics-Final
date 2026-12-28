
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
#include "headers/postprocessing.h"
#include "headers/ssao.h"

static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

// Camera
Camera camera;

static float FoV = 45.0f;
static float zNear = 100.0f;
static float zFar = 10000.0f;

static float depthFoV = 90.f;
static float depthNear = 100.f;
static float depthFar = 10000.f; 

// Lighting
glm::vec3 lightIntensity(5e6f, 5e6f, 5e6f);
glm::vec3 lightPosition(-275.0f, 1000.0f, 800.0f);

// Animation
static bool playAnimation = true;
static float playbackSpeed = 2.0f;

glm::vec3 horsePosition(0.f, 0.f, -10.f);

int year = 0;

const int ERA_COUNT = 3;

const std::string eras[ERA_COUNT] = {
    "Iron Age",
    "Medieval",
    "Modern"
};

int calculateYear(glm::vec3 position) {
    int calculatedYear =  (int) (position.z / 3000);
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
        "../src/model/grass/scene.gltf",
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

static glm::vec3 lightUp(0, 0, 1);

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

	GLuint depthFBO;
	GLuint depthTexture;
	const unsigned int SHADOW_WIDTH = 1024;
	const unsigned int SHADOW_HEIGHT = 1024;

	glGenFramebuffers(1, &depthFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);

	glGenTextures(1, &depthTexture);
	glBindTexture(GL_TEXTURE_2D, depthTexture);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };

    glTexParameterfv(
        GL_TEXTURE_2D,
        GL_TEXTURE_BORDER_COLOR,
        borderColor
    );

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_DEPTH_ATTACHMENT,
        GL_TEXTURE_2D,
        depthTexture,
        0
    );

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "Framebuffer is not complete!" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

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

    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    Target hdr = makeTarget(fbW, fbH, true);

    GLuint quadVAO;
    glGenVertexArrays(1, &quadVAO);
    GLuint blitProgram = LoadShadersFromFile("../src/shader/quad.vert", "../src/shader/blit.frag");

    Bloom bloom;
    bloom.initialize(fbW, fbH, "../src/shader/quad.vert", "../src/shader/bright.frag", "../src/shader/blur.frag", "../src/shader/composite.frag");
    
    SSAO ssao;
    ssao.initialize(fbW, fbH, "../src/shader/quad.vert", "../src/shader/ssao.frag", "../src/shader/ssao_blur.frag");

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
        
        if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS)
            bloom.enabled = !bloom.enabled;

        if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS)
            ssao.enabled = !ssao.enabled;

        // Update animation
        if (playAnimation)
        {
            time += deltaTime * playbackSpeed;
            bot.update(time);
        }

        lightPosition = glm::vec3(camera.getPosition().x - 275, 1000, camera.getPosition().z + 800);
        
        // lightPosition = glm::vec3(lightPosition.x, lightPosition.y, camera.getPosition().z);
        glm::mat4 lightView = glm::lookAt(lightPosition, lightPosition + glm::vec3(0.0f, -1.0f, 0.0f), lightUp);
		glm::mat4 lightProjection = glm::perspective(glm::radians(depthFoV), 1.0f, depthNear, depthFar);


		glm::mat4 lightVP = lightProjection * lightView;
        glm::mat4 vp = projectionMatrix * viewMatrix;

        glm::mat4 grassMatrix = glm::mat4(1.0f);
        grassMatrix = glm::translate(
            grassMatrix,
            glm::vec3(camera.getPosition().x, 200, camera.getPosition().z )
        );
        grassMatrix = glm::rotate(
            grassMatrix,
            glm::radians(-90.0f),
            glm::vec3(1.0f, 0.0f, 0.0f)
        );
        grassMatrix = glm::scale(
            grassMatrix,
            glm::vec3(5.0f, 1.0f, 5.0f)
        );

        glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, depthTexture);
		glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
		glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
		glClear(GL_DEPTH_BUFFER_BIT);

        std::vector<Chunk> nearbyCamera = chunkManager.getChunksNearCamera(camera.getPosition());
        for (auto i : nearbyCamera) {
            if (i.x != 0) {
                chunkManager.renderChunk(i, vp, lightVP, true);
            }
        }

        grass.render(vp, grassMatrix, lightVP, true);

        // Rendering

        /*glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glViewport(0, 0, windowWidth, windowHeight);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, depthTexture);
        glActiveTexture(GL_TEXTURE0);*/

        glBindFramebuffer(GL_FRAMEBUFFER, hdr.fbo);
        glViewport(0, 0, hdr.w, hdr.h);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        viewMatrix = camera.getViewMatrix();
        
        glm::mat4 modelMatrix = glm::mat4(1.0f);


        modelMatrix = glm::translate(
            modelMatrix,
            horsePosition
        );
        /*modelMatrix = glm::rotate(
            modelMatrix,
            glm::radians(180.f),
            glm::vec3(0.f, 1.f, 0.f)
        );*/
        modelMatrix = glm::scale(
            modelMatrix,
            glm::vec3(20.f, 20.f, 20.f)
        );

        horsePosition.z += 1;
        grass.render(vp, grassMatrix, lightVP, false);
        bot.render(vp, modelMatrix);

        year = calculateYear(camera.getPosition());

        skybox.updatePosition(camera.getPosition());
        skybox.render(vp);

        nearbyCamera = chunkManager.getChunksNearCamera(camera.getPosition());
        for (auto i : nearbyCamera) {
            if (i.x != 0) {
                chunkManager.renderChunk(i, vp, lightVP, false);
            }
        }

        ssao.run(hdr.depth, projectionMatrix);
        bloom.run(hdr.color, ssao.result(), ssao.enabled ? ssao.strength : 0.0f, fbW, fbH);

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
        // Swap buffers and process events
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Clean up
    bot.cleanup();

    glDeleteFramebuffers(1, &depthFBO);
	glDeleteTextures(1, &depthTexture);
    glfwTerminate();

    return 0;
}
