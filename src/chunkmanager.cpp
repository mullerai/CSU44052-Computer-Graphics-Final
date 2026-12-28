#include "headers/chunkmanager.h"
#include <iostream>

#include <glm/glm.hpp>
#include <random>
#include <glm/gtc/matrix_transform.hpp>

#include "headers/model.h"

int calculateYear(glm::vec3 position);
extern Model apartment;
extern Model church;
extern Model dolmen;
extern Model house;
extern Model ringfort;
extern Model roundhouse;
extern Model roundtower;

extern glm::vec3 lightIntensity;
extern glm::vec3 lightPosition;

ChunkManager::ChunkManager() {}

Chunk ChunkManager::getCameraChunk(glm::vec3 position) {
    Chunk cameraChunk;
    cameraChunk.x = (int)position.x/CHUNK_WIDTH;
    cameraChunk.z = (int)position.z/CHUNK_DEPTH;
    return cameraChunk;
}

std::vector<Chunk> ChunkManager::getChunksNearCamera(glm::vec3 position) {
    int start = -(VIEW_DISTANCE/2);
    std::vector<Chunk> nearby;
    for (int i = start; i < VIEW_DISTANCE+start; i++) {
        for (int j = start; j < VIEW_DISTANCE+start; j++) {
            Chunk newChunk;
            Chunk cameraChunk = ChunkManager::getCameraChunk(position);
            newChunk.x = cameraChunk.x-i;
            newChunk.z = cameraChunk.z-j;
            nearby.push_back(newChunk);
        }
    }
    return nearby;
}

void ChunkManager::printChunk(Chunk chunk) {
    std::cout << chunk.x << " " << chunk.z << std::endl;
}

void ChunkManager::renderChunk(Chunk chunk, glm::mat4 vp, glm::mat4 lightVP, bool depthPass) {
    size_t hash = hashChunk(chunk.x, chunk.z, 0);
    std::mt19937 rng(hash);
    std::uniform_int_distribution<int> dist(1, 3);
    int type = dist(rng);

    glm::vec3 expandedPosition(chunk.x*CHUNK_WIDTH, 0, chunk.z*CHUNK_DEPTH);
    int year = calculateYear(expandedPosition);
    
    glm::mat4 modelMatrix = glm::mat4(1.0f);

    modelMatrix = glm::translate(
        modelMatrix,
        expandedPosition
    );

    modelMatrix = glm::rotate(
        modelMatrix,
        glm::radians(-90.0f),
        glm::vec3(1.0f, 0.0f, 0.0f)
    );

    // iron age
    if (year == 0) {
        if (type == 1) {
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(1.0f, 1.0f, 1.0f)
            );
            dolmen.render(vp, modelMatrix, lightVP, depthPass);
        }
        if (type == 2) {
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(8.0f, 8.0f, 8.0f)
            );
            ringfort.render(vp, modelMatrix, lightVP, depthPass);
        }
        if (type == 3) {
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(8.0f, 8.0f, 8.0f)
            );
            roundhouse.render(vp, modelMatrix, lightVP, depthPass);
        }
    }
    // medieval
    if (year == 1) {
        if (type == 1) {
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(8.0f, 8.0f, 8.0f)
            );
            ringfort.render(vp, modelMatrix, lightPosition, lightIntensity);
        }
        if (type == 2) {
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(0.05f, 0.05f, 0.05f)
            );
            church.render(vp, modelMatrix, lightPosition, lightIntensity);
        }
        if (type == 3) {
            modelMatrix = glm::rotate(
                modelMatrix,
                glm::radians(90.0f),
                glm::vec3(1.0f, 0.0f, 0.0f)
            );
            modelMatrix = glm::translate(
                modelMatrix,
                glm::vec3(0, 100, 0)
            );

            modelMatrix = glm::rotate(
                modelMatrix,
                glm::radians(-90.0f),
                glm::vec3(1.0f, 0.0f, 0.0f)
            );
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(1.0f, 1.0f, 1.0f)
            );
            roundtower.render(vp, modelMatrix, lightPosition, lightIntensity);
        }
    }
    // modern
    if (year == 2) {
        if (type == 1) {
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(10.0f, 10.0f, 10.0f)
            );
            apartment.render(vp, modelMatrix, lightPosition, lightIntensity);
        }
        if (type == 2) {
            modelMatrix = glm::rotate(
                modelMatrix,
                glm::radians(90.0f),
                glm::vec3(1.0f, 0.0f, 0.0f)
            );
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(0.05f, 0.05f, 0.05f)
            );
            house.render(vp, modelMatrix, lightPosition, lightIntensity);
        }
        if (type == 3) {
            modelMatrix = glm::scale(
                modelMatrix,
                glm::vec3(0.05f, 0.05f, 0.05f)
            );
            church.render(vp, modelMatrix, lightPosition, lightIntensity);
        }
    }

}

size_t ChunkManager::hashChunk(int x, int z, size_t worldSeed = 0) {
    size_t h = worldSeed;
    h ^= std::hash<int>{}(x) + 0x9e3779b9 + (h << 6) + (h >> 2);
    h ^= std::hash<int>{}(z) + 0x9e3779b9 + (h << 6) + (h >> 2);
    return h;
}