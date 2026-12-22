#pragma once

#define CHUNK_WIDTH 400
#define CHUNK_DEPTH 400
#define VIEW_DISTANCE 5

#include <vector>
#include <glm/glm.hpp>

typedef struct {
    int x;
    int z;
} Chunk;

class ChunkManager {
    public:
        ChunkManager();

        Chunk getCameraChunk(glm::vec3 position);
        std::vector<Chunk> getChunksNearCamera(glm::vec3 position);
        
        void renderChunk(Chunk chunk, glm::mat4 vp, glm::mat4 lightVP, bool depthPass);
        void printChunk(Chunk chunk);
    private:
        size_t hashChunk(int x, int z, size_t worldSeed);
};