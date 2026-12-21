#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <vector>
#include <cstddef>

#include "particles.hpp"

class Renderer
{
private:
    GLFWwindow* window = nullptr;
    bool glfwInitialized = false;

    // OpenGL objects
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint instanceVBO = 0;
    GLuint shaderProgram = 0;

    // Shader uniform
    GLint worldSizeLocation = -1;

    // World dimensions
    float worldWidth;
    float worldHeight;

    // Unit circle resolution
    static constexpr int CircleSegments = 32;

    // Data uploaded for each particle instance
    struct ParticleInstance
    {
        float x;
        float y;
        float radius;
    };

    std::vector<float> vertices;
    std::vector<ParticleInstance> instances;

    // Internal initialization
    void createUnitCircle();
    void createShaders();

public:
    Renderer(int width, int height);
    ~Renderer();

    // Initialization
    bool initialize();

    // Window operations
    bool shouldClose();
    void pollEvents();

    // Frame operations
    void beginFrame();
    void endFrame();

    // Instanced rendering
    void drawParticles(
        const Particle* particles,
        std::size_t count
    );

    // Cleanup
    void shutdown();
};