#include "renderer.hpp"

#include <iostream>
#include <cmath>
#include <cstddef>
#include <limits>

// ==================================================
// CONSTRUCTOR
// ==================================================

Renderer::Renderer(int width, int height)
    : worldWidth(static_cast<float>(width)),
      worldHeight(static_cast<float>(height))
{
    if (!glfwInit())
    {
        std::cerr << "GLFW initialization failed\n";
        return;
    }

    glfwInitialized = true;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    window = glfwCreateWindow(
        width,
        height,
        "Particle World",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "Window creation failed\n";
        shutdown();
        return;
    }

    glfwMakeContextCurrent(window);

    // Disable VSync for benchmarking.
    glfwSwapInterval(0);

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
    {
        std::cerr << "GLEW initialization failed\n";
        shutdown();
        return;
    }

    // Clear any initialization error from GLEW.
    glGetError();

    glViewport(0, 0, width, height);

    std::cout << "OpenGL initialized successfully\n";
}

// ==================================================
// DESTRUCTOR
// ==================================================

Renderer::~Renderer()
{
    shutdown();
}

// ==================================================
// INITIALIZATION
// ==================================================

bool Renderer::initialize()
{
    if (!window)
        return false;

    createUnitCircle();

    createShaders();

    if (shaderProgram == 0)
        return false;

    worldSizeLocation =
        glGetUniformLocation(
            shaderProgram,
            "worldSize"
        );

    if (worldSizeLocation == -1)
    {
        std::cerr << "worldSize uniform not found\n";
        return false;
    }

    std::cout << "Renderer initialized successfully\n";

    return true;
}

// ==================================================
// CREATE UNIT CIRCLE
// ==================================================

void Renderer::createUnitCircle()
{
    vertices.clear();

    vertices.reserve((CircleSegments + 2) * 2);

    // Centre vertex.
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);

    const float PI = 3.14159265358979323846f;

    // Perimeter vertices.
    for (int i = 0; i <= CircleSegments; i++)
    {
        float angle =
            2.0f * PI *
            static_cast<float>(i) /
            static_cast<float>(CircleSegments);

        float x = std::cos(angle);
        float y = std::sin(angle);

        vertices.push_back(x);
        vertices.push_back(y);
    }

    // Create OpenGL objects.
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &instanceVBO);

    glBindVertexArray(VAO);

    // ------------------------------------------
    // VBO 1: Unit circle geometry
    // ------------------------------------------

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            vertices.size() * sizeof(float)
        ),
        vertices.data(),
        GL_STATIC_DRAW
    );

    // Attribute 0: Unit circle position.
    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        2 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(0);

    // ------------------------------------------
    // VBO 2: Particle instance data
    // ------------------------------------------

    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

    // Initially empty. Data is uploaded every frame.
    glBufferData(
        GL_ARRAY_BUFFER,
        0,
        nullptr,
        GL_STREAM_DRAW
    );

    // Attribute 1: Particle position (x, y).
    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ParticleInstance),
        (void*)offsetof(ParticleInstance, x)
    );

    glEnableVertexAttribArray(1);

    // Advance once per particle instance.
    glVertexAttribDivisor(1, 1);

    // Attribute 2: Particle radius.
    glVertexAttribPointer(
        2,
        1,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ParticleInstance),
        (void*)offsetof(ParticleInstance, radius)
    );

    glEnableVertexAttribArray(2);

    // Advance once per particle instance.
    glVertexAttribDivisor(2, 1);

    // Unbind.
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    std::cout << "Unit circle created\n";
}

// ==================================================
// CREATE SHADERS
// ==================================================

void Renderer::createShaders()
{
    // ------------------------------------------
    // Vertex shader
    // ------------------------------------------

    const char* vertexSource = R"(
        #version 330 core

        // Shared unit-circle geometry.
        layout(location = 0) in vec2 aPosition;

        // Per-instance particle information.
        layout(location = 1) in vec2 instancePosition;
        layout(location = 2) in float instanceRadius;

        uniform vec2 worldSize;

        void main()
        {
            // Scale and translate the unit circle.
            vec2 worldPosition =
                aPosition * instanceRadius +
                instancePosition;

            // Convert world coordinates to NDC.
            vec2 normalizedPosition =
                (worldPosition / worldSize) * 2.0 - 1.0;

            gl_Position = vec4(
                normalizedPosition,
                0.0,
                1.0
            );
        }
    )";

    // ------------------------------------------
    // Fragment shader
    // ------------------------------------------

    const char* fragmentSource = R"(
        #version 330 core

        out vec4 FragColor;

        void main()
        {
            FragColor = vec4(
                0.2,
                0.7,
                1.0,
                1.0
            );
        }
    )";

    GLint success = GL_FALSE;
    GLchar infoLog[512];

    // ------------------------------------------
    // Compile vertex shader
    // ------------------------------------------

    GLuint vertexShader =
        glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(
        vertexShader,
        1,
        &vertexSource,
        nullptr
    );

    glCompileShader(vertexShader);

    glGetShaderiv(
        vertexShader,
        GL_COMPILE_STATUS,
        &success
    );

    if (!success)
    {
        glGetShaderInfoLog(
            vertexShader,
            sizeof(infoLog),
            nullptr,
            infoLog
        );

        std::cerr
            << "Vertex shader compilation failed:\n"
            << infoLog << '\n';

        glDeleteShader(vertexShader);
        return;
    }

    // ------------------------------------------
    // Compile fragment shader
    // ------------------------------------------

    GLuint fragmentShader =
        glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(
        fragmentShader,
        1,
        &fragmentSource,
        nullptr
    );

    glCompileShader(fragmentShader);

    glGetShaderiv(
        fragmentShader,
        GL_COMPILE_STATUS,
        &success
    );

    if (!success)
    {
        glGetShaderInfoLog(
            fragmentShader,
            sizeof(infoLog),
            nullptr,
            infoLog
        );

        std::cerr
            << "Fragment shader compilation failed:\n"
            << infoLog << '\n';

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return;
    }

    // ------------------------------------------
    // Link shader program
    // ------------------------------------------

    shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);

    glLinkProgram(shaderProgram);

    glGetProgramiv(
        shaderProgram,
        GL_LINK_STATUS,
        &success
    );

    if (!success)
    {
        glGetProgramInfoLog(
            shaderProgram,
            sizeof(infoLog),
            nullptr,
            infoLog
        );

        std::cerr
            << "Shader linking failed:\n"
            << infoLog << '\n';

        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

// ==================================================
// DRAW PARTICLES - INSTANCED RENDERING
// ==================================================

void Renderer::drawParticles(
    const Particle* particles,
    std::size_t count
)
{
    if (particles == nullptr || count == 0)
        return;

    if (count > static_cast<std::size_t>(
                    std::numeric_limits<GLsizei>::max()))
    {
        std::cerr << "Too many particles to draw in one call\n";
        return;
    }

    // ------------------------------------------
    // Prepare instance data
    // ------------------------------------------

    instances.resize(count);

    for (std::size_t i = 0; i < count; i++)
    {
        instances[i].x = particles[i].position.x;
        instances[i].y = particles[i].position.y;
        instances[i].radius = particles[i].radius;
    }

    // ------------------------------------------
    // Activate shader
    // ------------------------------------------

    glUseProgram(shaderProgram);

    glUniform2f(
        worldSizeLocation,
        worldWidth,
        worldHeight
    );

    // ------------------------------------------
    // Upload all particle data
    // ------------------------------------------

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            instances.size() * sizeof(ParticleInstance)
        ),
        instances.data(),
        GL_STREAM_DRAW
    );

    // ------------------------------------------
    // ONE DRAW CALL FOR ALL PARTICLES
    // ------------------------------------------

    glDrawArraysInstanced(
        GL_TRIANGLE_FAN,
        0,
        CircleSegments + 2,
        static_cast<GLsizei>(count)
    );

    glBindVertexArray(0);
}

// ==================================================
// BEGIN FRAME
// ==================================================

void Renderer::beginFrame()
{
    glClearColor(
        0.05f,
        0.05f,
        0.08f,
        1.0f
    );

    glClear(GL_COLOR_BUFFER_BIT);
}

// ==================================================
// END FRAME
// ==================================================

void Renderer::endFrame()
{
    if (window)
        glfwSwapBuffers(window);
}

// ==================================================
// POLL EVENTS
// ==================================================

void Renderer::pollEvents()
{
    glfwPollEvents();
}

// ==================================================
// WINDOW STATE
// ==================================================

bool Renderer::shouldClose()
{
    return !window ||
           glfwWindowShouldClose(window);
}

// ==================================================
// SHUTDOWN
// ==================================================

void Renderer::shutdown()
{
    if (window)
    {
        // Ensure the correct context is current.
        glfwMakeContextCurrent(window);

        if (instanceVBO != 0)
        {
            glDeleteBuffers(1, &instanceVBO);
            instanceVBO = 0;
        }

        if (VBO != 0)
        {
            glDeleteBuffers(1, &VBO);
            VBO = 0;
        }

        if (VAO != 0)
        {
            glDeleteVertexArrays(1, &VAO);
            VAO = 0;
        }

        if (shaderProgram != 0)
        {
            glDeleteProgram(shaderProgram);
            shaderProgram = 0;
        }

        glfwDestroyWindow(window);
        window = nullptr;
    }

    if (glfwInitialized)
    {
        glfwTerminate();
        glfwInitialized = false;
    }
}