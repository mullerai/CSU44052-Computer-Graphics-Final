#pragma once

#define CHUNK_WIDTH 400
#define CHUNK_DEPTH 400

#include <glm/glm.hpp>

typedef struct {
    int x;
    int z;
} Chunk;

class ChunkManager {
    public:
        ChunkManager();

        Chunk getCameraChunk(glm::vec3 position);
        void printChunk(Chunk chunk);
};