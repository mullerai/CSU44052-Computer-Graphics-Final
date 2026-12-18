#include "headers/chunkmanager.h"
#include <iostream>

ChunkManager::ChunkManager() {}

Chunk ChunkManager::getCameraChunk(glm::vec3 position) {
    Chunk cameraChunk;
    cameraChunk.x = (int)position.x/CHUNK_WIDTH;
    cameraChunk.z = (int)position.z/CHUNK_DEPTH;
    return cameraChunk;
}

void ChunkManager::printChunk(Chunk chunk) {
    std::cout << chunk.x << " " << chunk.z << std::endl;
}