#pragma once

#include "postprocessing.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <random>
#include <vector>
#include <iostream>

class SSAO {
    public:
        bool enabled = true;
        int kernelSize = 16;
        float radius = 100.0f;
        float bias = 1.0f;
        float power = 1.5f;
        float strength = 0.8f;
        Target raw, blurred;
        GLuint ssaoProgram = 0;
        GLuint blurProgram = 0;
        GLuint noiseTex = 0;
        GLuint vao = 0;
        std::vector<glm::vec3> kernel;

        void initialize(int width, int height, const char* quadVert, const char* ssaoFrag, const char* blurFrag) {
            ssaoProgram = LoadShadersFromFile(quadVert, ssaoFrag);
            blurProgram = LoadShadersFromFile(quadVert, blurFrag);

            raw = makeTarget(width, height, false, GL_R8, GL_RED, GL_UNSIGNED_BYTE);
            blurred = makeTarget(width, height, false, GL_R8, GL_RED, GL_UNSIGNED_BYTE);

            // https://learnopengl.com/Advanced-Lighting/SSAO
            std::mt19937 rng(1234);
            std::uniform_real_distribution<float> rnd(0.0f, 1.0f);

            kernel.resize(64);
            for (int i = 0; i < 64; ++i) {
                glm::vec3 s(
                    rnd(rng) * 2.0f - 1.0f,
                    rnd(rng) * 2.0f - 1.0f,
                    rnd(rng)
                );
                s = glm::normalize(s) * rnd(rng);
                float scale = (float)i / 64.0f;
                scale = glm::mix(0.1f, 1.0f, scale * scale);
                kernel[i] = s * scale;
            }

            std::vector<glm::vec3> noise;
            noise.reserve(16);
            for (unsigned int i = 0; i < 16; i++) {
                glm::vec3 n(
                    rnd(rng) * 2.0f - 1.0f,
                    rnd(rng) * 2.0f - 1.0f,
                    0.0f
                );
                noise.push_back(n);
            }

            glGenTextures(1, &noiseTex);
            glBindTexture(GL_TEXTURE_2D, noiseTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, 4, 4, 0, GL_RGB, GL_FLOAT, noise.data());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

            glGenVertexArrays(1, &vao);
        }

        void run(GLuint depthTex, const glm::mat4& projection) {
            if (!enabled) return;

            glDisable(GL_DEPTH_TEST);
            glBindVertexArray(vao);

            glBindFramebuffer(GL_FRAMEBUFFER, raw.fbo);
            glViewport(0, 0, raw.w, raw.h);
            glUseProgram(ssaoProgram);

            static bool printed = false;
            if (!printed) {
                printed = true;
                for (const char* name : {"depthTex", "noiseTex", "samples", "kernelSize", "projection",
                                        "invProjection", "noiseScale", "radius", "bias", "power"})
                    std::cout << name << ": " << glGetUniformLocation(ssaoProgram, name) << "\n";
            }

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, depthTex);
            glActiveTexture(GL_TEXTURE4);
            glBindTexture(GL_TEXTURE_2D, noiseTex);

            const glm::mat4 invProjection = glm::inverse(projection);
            int n = kernelSize;
            if (n > 64) n = 64;
            if (n < 1)  n = 1;

            glUniform1i(glGetUniformLocation(ssaoProgram, "depthTex"), 0);
            glUniform1i(glGetUniformLocation(ssaoProgram, "noiseTex"), 4);

            glUniform3fv(glGetUniformLocation(ssaoProgram, "samples"), 64, glm::value_ptr(kernel[0]));
            glUniform1i(glGetUniformLocation(ssaoProgram, "kernelSize"), n);
            glUniformMatrix4fv(glGetUniformLocation(ssaoProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
            glUniformMatrix4fv(glGetUniformLocation(ssaoProgram, "invProjection"), 1, GL_FALSE, glm::value_ptr(invProjection));
            glUniform2f(glGetUniformLocation(ssaoProgram, "noiseScale"), raw.w / 4.0f, raw.h / 4.0f);
            glUniform1f(glGetUniformLocation(ssaoProgram, "radius"), radius);
            glUniform1f(glGetUniformLocation(ssaoProgram, "bias"), bias);
            glUniform1f(glGetUniformLocation(ssaoProgram, "power"), power);
            glDrawArrays(GL_TRIANGLES, 0, 3);

            glBindFramebuffer(GL_FRAMEBUFFER, blurred.fbo);
            glViewport(0, 0, blurred.w, blurred.h);
            glUseProgram(blurProgram);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, raw.color);
            glUniform1i(glGetUniformLocation(blurProgram, "aoTex"), 0);
            glDrawArrays(GL_TRIANGLES, 0, 3);

            glBindVertexArray(0);
            glEnable(GL_DEPTH_TEST);
        }

        GLuint result() const { return blurred.color; }

};