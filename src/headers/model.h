#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <tiny_gltf.h>
#include <render/shader.h>
#include <algorithm>

#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <cassert>

#ifndef BUFFER_OFFSET
#define BUFFER_OFFSET(i) ((char*)nullptr + (i))
#endif

extern glm::vec3 lightIntensity;
extern glm::vec3 lightPosition;

class Model {
public:
    struct PrimitiveObject {
        GLuint vao = 0;
        std::map<int, GLuint> vbos;

        GLuint textureID = 0;
        glm::vec4 baseColor = glm::vec4(1.0f);
    };

    tinygltf::Model gltfModel;
    std::vector<PrimitiveObject> primitiveObjects;

    GLuint programID = 0;
    GLuint mvpMatrixID = 0;
    GLuint modelMatrixID = 0;
    GLuint lightPositionID = 0;
    GLuint lightIntensityID = 0;

    std::map<int, GLuint> imageCache;
    GLuint whiteTexture = 0;

    GLint depthMapID = -1;
    GLint depthPassID = -1;
    GLint lightSpaceMatrixID = -1;
    GLint baseColorID = -1;

    bool loadModel(tinygltf::Model& model, const char* filename) {
        tinygltf::TinyGLTF loader;
        std::string err;
        std::string warn;

        const bool loaded = loader.LoadASCIIFromFile(&model, &err, &warn, filename);

        if (!warn.empty()) std::cout << "TinyGLTF warning: " << warn << '\n';
        if (!err.empty())  std::cerr << "TinyGLTF error: " << err << '\n';

        if (loaded)
            std::cout << "Loaded glTF: " << filename << '\n';
        else
            std::cerr << "Failed to load glTF: " << filename << '\n';

        return loaded;
    }

    bool initialize(const char* filepath,
                    const char* vertexShaderPath,
                    const char* fragmentShaderPath) {
        if (!loadModel(gltfModel, filepath))
            return false;

        if (gltfModel.scenes.empty()) {
            std::cerr << "glTF contains no scenes: " << filepath << '\n';
            return false;
        }

        primitiveObjects.clear();
        const int sceneIndex = (gltfModel.defaultScene >= 0)
            ? gltfModel.defaultScene : 0;

        if (sceneIndex >= static_cast<int>(gltfModel.scenes.size())) {
            std::cerr << "Invalid default scene in: " << filepath << '\n';
            return false;
        }

        const tinygltf::Scene& scene = gltfModel.scenes[sceneIndex];
        for (int nodeIndex : scene.nodes) {
            if (nodeIndex >= 0 && nodeIndex < static_cast<int>(gltfModel.nodes.size()))
                bindModelNodes(gltfModel.nodes[nodeIndex]);
        }

        programID = LoadShadersFromFile(vertexShaderPath, fragmentShaderPath);
        if (programID == 0) {
            std::cerr << "Failed to load model shaders.\n";
            return false;
        }

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        modelMatrixID = glGetUniformLocation(programID, "modelMatrix");
        lightPositionID = glGetUniformLocation(programID, "lightPosition");
        lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
        lightSpaceMatrixID = glGetUniformLocation(programID, "lightSpaceMatrix");
        depthMapID = glGetUniformLocation(programID, "depthMap");
        depthPassID = glGetUniformLocation(programID, "depthPass");
        baseColorID = glGetUniformLocation(programID, "baseColor");

        return true;
    }

    GLuint getWhiteTexture() {
        if (whiteTexture == 0) {
            unsigned char white[4] = {255, 255, 255, 255};
            glGenTextures(1, &whiteTexture);
            glBindTexture(GL_TEXTURE_2D, whiteTexture);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, white);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        }
        return whiteTexture;
    }

    GLuint loadGLTexture(int textureIndex) {
        if (textureIndex < 0 ||
            textureIndex >= static_cast<int>(gltfModel.textures.size()))
            return getWhiteTexture();

        const tinygltf::Texture& texture = gltfModel.textures[textureIndex];
        if (texture.source < 0 ||
            texture.source >= static_cast<int>(gltfModel.images.size()))
            return getWhiteTexture();

        auto it = imageCache.find(texture.source);
        if (it != imageCache.end()) return it->second;

        const tinygltf::Image& image = gltfModel.images[texture.source];
        if (image.image.empty() || image.width <= 0 || image.height <= 0)
            return getWhiteTexture();

        GLenum format = GL_RGBA;
        if (image.component == 1) format = GL_RED;
        else if (image.component == 2) format = GL_RG;
        else if (image.component == 3) format = GL_RGB;

        GLenum type = (image.bits == 16)
            ? GL_UNSIGNED_SHORT : GL_UNSIGNED_BYTE;

        GLint wrapS = GL_REPEAT, wrapT = GL_REPEAT;
        if (texture.sampler >= 0 &&
            texture.sampler < static_cast<int>(gltfModel.samplers.size())) {
            const tinygltf::Sampler& s = gltfModel.samplers[texture.sampler];
            if (s.wrapS > 0) wrapS = s.wrapS;
            if (s.wrapT > 0) wrapT = s.wrapT;
        }

        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapS);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, format,
                     image.width, image.height, 0,
                     format, type, image.image.data());
        glGenerateMipmap(GL_TEXTURE_2D);

        imageCache[texture.source] = tex;
        return tex;
    }

    void bindModelNodes(const tinygltf::Node& node) {
        if (node.mesh >= 0 && node.mesh < static_cast<int>(gltfModel.meshes.size()))
            bindMesh(gltfModel.meshes[node.mesh]);

        for (int childIndex : node.children) {
            if (childIndex >= 0 && childIndex < static_cast<int>(gltfModel.nodes.size()))
                bindModelNodes(gltfModel.nodes[childIndex]);
        }
    }

    void bindMesh(const tinygltf::Mesh& mesh) {
        for (const tinygltf::Primitive& primitive : mesh.primitives) {
            PrimitiveObject object;
            glGenVertexArrays(1, &object.vao);
            glBindVertexArray(object.vao);

            // Upload the bufferViews referenced by this primitive's attributes
            // and index accessor.
            std::vector<int> usedBufferViews;
            for (const auto& attribute : primitive.attributes) {
                const tinygltf::Accessor& accessor = gltfModel.accessors[attribute.second];
                if (std::find(usedBufferViews.begin(), usedBufferViews.end(),
                              accessor.bufferView) == usedBufferViews.end())
                    usedBufferViews.push_back(accessor.bufferView);
            }
            if (primitive.indices >= 0) {
                const tinygltf::Accessor& accessor = gltfModel.accessors[primitive.indices];
                if (std::find(usedBufferViews.begin(), usedBufferViews.end(),
                              accessor.bufferView) == usedBufferViews.end())
                    usedBufferViews.push_back(accessor.bufferView);
            }

            for (int viewIndex : usedBufferViews) {
                const tinygltf::BufferView& view = gltfModel.bufferViews[viewIndex];
                const tinygltf::Buffer& buffer = gltfModel.buffers[view.buffer];
                const GLenum target = (view.target == 0) ? GL_ARRAY_BUFFER : view.target;

                GLuint vbo = 0;
                glGenBuffers(1, &vbo);
                glBindBuffer(target, vbo);
                glBufferData(target, view.byteLength,
                             buffer.data.data() + view.byteOffset, GL_STATIC_DRAW);
                object.vbos[viewIndex] = vbo;
            }

            for (const auto& attribute : primitive.attributes) {
                const std::string& name = attribute.first;
                const tinygltf::Accessor& accessor = gltfModel.accessors[attribute.second];
                const tinygltf::BufferView& view = gltfModel.bufferViews[accessor.bufferView];

                GLuint location = 0;
                if (name == "POSITION") location = 0;
                else if (name == "TEXCOORD_0") location = 1;
                else if (name == "NORMAL") location = 2;
                else continue;

                const int componentCount = (accessor.type == TINYGLTF_TYPE_SCALAR)
                    ? 1 : accessor.type;

                glBindBuffer(GL_ARRAY_BUFFER, object.vbos[accessor.bufferView]);
                glEnableVertexAttribArray(location);
                glVertexAttribPointer(
                    location,
                    componentCount,
                    accessor.componentType,
                    accessor.normalized ? GL_TRUE : GL_FALSE,
                    accessor.ByteStride(view),
                    BUFFER_OFFSET(accessor.byteOffset)
                );
            }

            object.textureID = getWhiteTexture();
            object.baseColor = glm::vec4(1.0f);

            if (primitive.material >= 0 &&
                primitive.material < static_cast<int>(gltfModel.materials.size())) {
                const tinygltf::Material& mat = gltfModel.materials[primitive.material];
                const tinygltf::PbrMetallicRoughness& pbr = mat.pbrMetallicRoughness;

                if (pbr.baseColorFactor.size() == 4) {
                    object.baseColor = glm::vec4(
                        static_cast<float>(pbr.baseColorFactor[0]),
                        static_cast<float>(pbr.baseColorFactor[1]),
                        static_cast<float>(pbr.baseColorFactor[2]),
                        static_cast<float>(pbr.baseColorFactor[3]));
                }
                if (pbr.baseColorTexture.index >= 0) {
                    object.textureID = loadGLTexture(pbr.baseColorTexture.index);
                }
            }

            primitiveObjects.push_back(object);
            glBindVertexArray(0);
        }
    }

    void drawModelNodes(const tinygltf::Node& node, std::size_t& primitiveIndex) {
        if (node.mesh >= 0 && node.mesh < static_cast<int>(gltfModel.meshes.size())) {
            const tinygltf::Mesh& mesh = gltfModel.meshes[node.mesh];
            for (const tinygltf::Primitive& primitive : mesh.primitives) {
                if (primitiveIndex >= primitiveObjects.size()) return;

                const PrimitiveObject& object = primitiveObjects[primitiveIndex++];

                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, object.textureID);
                if (baseColorID >= 0)
                    glUniform4fv(baseColorID, 1, &object.baseColor[0]);

                glBindVertexArray(object.vao);

                if (primitive.indices >= 0) {
                    const tinygltf::Accessor& indexAccessor =
                        gltfModel.accessors[primitive.indices];
                    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,
                                 object.vbos.at(indexAccessor.bufferView));

                    glDrawElements(
                        (primitive.mode >= 0) ? primitive.mode : GL_TRIANGLES,
                        static_cast<GLsizei>(indexAccessor.count),
                        indexAccessor.componentType,
                        BUFFER_OFFSET(indexAccessor.byteOffset)
                    );
                }
                glBindVertexArray(0);
            }
        }

        for (int childIndex : node.children) {
            if (childIndex >= 0 && childIndex < static_cast<int>(gltfModel.nodes.size()))
                drawModelNodes(gltfModel.nodes[childIndex], primitiveIndex);
        }
    }

    void render(glm::mat4 cameraMatrix, glm::mat4 modelMatrix, glm::mat4 lightVP, bool depthPass) {
		glUseProgram(programID);

		glActiveTexture(GL_TEXTURE0);
    	glBindTexture(GL_TEXTURE_2D, whiteTexture);

		glUniform1i(depthPassID, depthPass);
		glUniform1i(depthMapID, 1);
		glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, &lightVP[0][0]);
		
		// Set camera
		glm::mat4 mvp = cameraMatrix * modelMatrix;
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
		glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);
		glUniform3fv(lightPositionID, 1, &lightPosition[0]);
		glUniform3fv(lightIntensityID, 1, &lightIntensity[0]);


		// Draw the GLTF model
		std::size_t primitiveIndex = 0;
        const int sceneIndex = (gltfModel.defaultScene >= 0)
            ? gltfModel.defaultScene : 0;
        if (sceneIndex < static_cast<int>(gltfModel.scenes.size())) {
            for (int nodeIndex : gltfModel.scenes[sceneIndex].nodes) {
                if (nodeIndex >= 0 &&
                    nodeIndex < static_cast<int>(gltfModel.nodes.size())) {

                    drawModelNodes(
                        gltfModel.nodes[nodeIndex],
                        primitiveIndex
                    );
                }
            }
        }
	}

    void render(const glm::mat4& cameraMatrix,
            const glm::mat4& modelMatrix,
            const glm::vec3& lightPosition,
            const glm::vec3& lightIntensity) {

        glUseProgram(programID);

        glActiveTexture(GL_TEXTURE0);

        // Set texture sampler
        GLint diffuseTextureID =
            glGetUniformLocation(programID, "diffuseTexture");

        glUniform1i(diffuseTextureID, 0);

        // Calculate and upload MVP matrix
        glm::mat4 mvp = cameraMatrix * modelMatrix;

        if (mvpMatrixID >= 0)
            glUniformMatrix4fv(
                mvpMatrixID, 1, GL_FALSE, &mvp[0][0]
            );

        // Upload model matrix
        if (modelMatrixID >= 0)
            glUniformMatrix4fv(
                modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]
            );

        // Upload lighting information
        if (lightPositionID >= 0)
            glUniform3fv(
                lightPositionID, 1, &lightPosition[0]
            );

        if (lightIntensityID >= 0)
            glUniform3fv(
                lightIntensityID, 1, &lightIntensity[0]
            );

        // Draw all model primitives
        std::size_t primitiveIndex = 0;
        const int sceneIndex = (gltfModel.defaultScene >= 0)
            ? gltfModel.defaultScene : 0;
        if (sceneIndex < static_cast<int>(gltfModel.scenes.size())) {
            for (int nodeIndex : gltfModel.scenes[sceneIndex].nodes) {
                if (nodeIndex >= 0 &&
                    nodeIndex < static_cast<int>(gltfModel.nodes.size())) {

                    drawModelNodes(
                        gltfModel.nodes[nodeIndex],
                        primitiveIndex
                    );
                }
            }
        }
        glBindVertexArray(0);
        glUseProgram(0);
    }

    void cleanup() {
        for (const PrimitiveObject& object : primitiveObjects) {
            if (object.vao) glDeleteVertexArrays(1, &object.vao);
            for (const auto& entry : object.vbos) {
                const GLuint buffer = entry.second;
                glDeleteBuffers(1, &buffer);
            }
        }
        primitiveObjects.clear();

        for (const auto& entry : imageCache) {
            const GLuint tex = entry.second;
            glDeleteTextures(1, &tex);
        }
        imageCache.clear();

        if (whiteTexture) {
            glDeleteTextures(1, &whiteTexture);
            whiteTexture = 0;
        }
        if (programID) {
            glDeleteProgram(programID);
            programID = 0;
        }
    }
};