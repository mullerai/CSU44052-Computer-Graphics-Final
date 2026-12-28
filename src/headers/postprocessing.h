#pragma once

#include <glad/gl.h>
#include <render/shader.h>
#include <iostream>

struct Target {
    GLuint fbo = 0, color = 0, depth = 0;
    int w = 0, h = 0;
};

Target makeTarget(int w, int h, bool withDepth, GLint internalFormat = GL_RGBA16F, GLenum format = GL_RGBA, GLenum type = GL_FLOAT) {
    Target t;
    t.w = w;
    t.h = h;

    glGenTextures(1, &t.color);
    glBindTexture(GL_TEXTURE_2D, t.color);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &t.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.color, 0);

    if (withDepth) {
        glGenTextures(1, &t.depth);
        glBindTexture(GL_TEXTURE_2D, t.depth);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0,
                     GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
    }

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "Framebuffer incomplete (" << w << "x" << h << ")\n";

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return t;
}

class Bloom {
    public:
        bool enabled = true;
        bool toneMapping = false;
        float threshold = 0.7f;
        float strength = 0.6f;
        float exposure = 1.0f;
        int blurPasses = 8;
        Target ping[2];
        GLuint brightProgram = 0;
        GLuint blurProgram = 0;
        GLuint compositeProgram = 0;
        GLuint vao = 0;
        void initialize(int width, int height, const char* quadVert, const char* brightFrag, const char* blurFrag, const char* compositeFrag) {
            brightProgram = LoadShadersFromFile(quadVert, brightFrag);
            blurProgram = LoadShadersFromFile(quadVert, blurFrag);
            compositeProgram = LoadShadersFromFile(quadVert, compositeFrag);

            ping[0] = makeTarget(width / 2, height / 2, false);
            ping[1] = makeTarget(width / 2, height / 2, false);
            glGenVertexArrays(1, &vao);
        }
        void run(GLuint sceneColor, GLuint aoTexture, float aoStrength, int screenW, int screenH) {
            glDisable(GL_DEPTH_TEST);
            glBindVertexArray(vao);
            int result = 0;
            if (enabled) {
                glBindFramebuffer(GL_FRAMEBUFFER, ping[0].fbo);
                glViewport(0, 0, ping[0].w, ping[0].h);
                glUseProgram(brightProgram);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, sceneColor);
                glUniform1i(glGetUniformLocation(brightProgram, "scene"), 0);
                glUniform1f(glGetUniformLocation(brightProgram, "threshold"), threshold);
                glDrawArrays(GL_TRIANGLES, 0, 3);
                glUseProgram(blurProgram);
                glUniform1i(glGetUniformLocation(blurProgram, "image"), 0);
                const GLint horizontalLoc = glGetUniformLocation(blurProgram, "horizontal");

                bool horizontal = true;
                int src = 0;
                for (int i = 0; i < blurPasses; ++i) {
                    const int dst = 1 - src;
                    glBindFramebuffer(GL_FRAMEBUFFER, ping[dst].fbo);
                    glBindTexture(GL_TEXTURE_2D, ping[src].color);
                    glUniform1i(horizontalLoc, horizontal ? 1 : 0);
                    glDrawArrays(GL_TRIANGLES, 0, 3);
                    src = dst;
                    horizontal = !horizontal;
                }
                result = src;
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, screenW, screenH);
            glUseProgram(compositeProgram);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, sceneColor);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, ping[result].color);
            glActiveTexture(GL_TEXTURE3);
            glBindTexture(GL_TEXTURE_2D, aoTexture ? aoTexture : sceneColor);

            glUniform1i(glGetUniformLocation(compositeProgram, "scene"), 0);
            glUniform1i(glGetUniformLocation(compositeProgram, "bloom"), 2);
            glUniform1i(glGetUniformLocation(compositeProgram, "ao"), 3);
            glUniform1f(glGetUniformLocation(compositeProgram, "aoStrength"), aoTexture ? aoStrength : 0.0f);
            glUniform1f(glGetUniformLocation(compositeProgram, "bloomStrength"), enabled ? strength : 0.0f);
            glUniform1f(glGetUniformLocation(compositeProgram, "exposure"), exposure);
            glUniform1i(glGetUniformLocation(compositeProgram, "toneMap"), toneMapping ? 1 : 0);
            glDrawArrays(GL_TRIANGLES, 0, 3);

            glActiveTexture(GL_TEXTURE0);
            glBindVertexArray(0);
            glEnable(GL_DEPTH_TEST);
        }
};