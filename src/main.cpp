
#include <iostream>
#include <chrono>
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstddef>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "config.hpp"
#include "benchmark.hpp"
#include "particles.hpp"
#include "randomiser.hpp"
#include "particleSystem.hpp"
#include "world.hpp"
#include "renderer.hpp"
#include "collision.hpp"
#include "spatialGrid.hpp"

using Clock = std::chrono::steady_clock;

// ==================================================
// RUN ONE PARTICLE COUNT
// ==================================================

int run(int count)
{
    // ------------------------------------------
    // Initialize simulation
    // ------------------------------------------

    Randomiser randomiser(12345);

    ParticleSystem particleSystem;

    World world(
        WORLD_WIDTH,
        WORLD_HEIGHT
    );

    Renderer renderer(
        WORLD_WIDTH,
        WORLD_HEIGHT
    );

    if (!renderer.initialize())
    {
        std::cerr << "Renderer initialization failed\n";
        return -1;
    }

    particleSystem.initialize(
        randomiser,
        world,
        count
    );

    auto& particles =
        particleSystem.getParticles();

    SpatialGrid grid(1280,720,20);
    std::vector<int> nearby;

    std::cout
        << "\n\n========================================\n"
        << "Starting test: "
        << count << " particles\n"
        << "========================================\n";

    // ------------------------------------------
    // Performance tracking
    // ------------------------------------------

    PerformanceStats stats;

    std::vector<FrameDiagnostic> diagnostics;

    int totalFrames =
        WARMUP_FRAMES + MEASURED_FRAMES;

    int frameCount = 0;

    // ==========================================
    // MAIN LOOP
    // ==========================================
    
    auto lastTime  = Clock::now();

    // Real time saved up, waiting to be simulated.
    double jar = 0.0;
    int steps = 0;

    while (
        !renderer.shouldClose() && (!BENCHMARKMODE || frameCount < totalFrames) 
    )
    {
        auto frameStart = Clock::now();

        double frameseconds = std::chrono::duration<double>(frameStart-lastTime).count();

        lastTime = frameStart;

        // The min stops one long freeze from causing a huge pile of steps.
        jar += std::min(frameseconds, 0.05) * SIM_SPEED;

        // Totals for this frame. A frame can run 0, 1 or several steps.
        int stepsThisFrame = 0;
        int collisionCount = 0;
        long long checks = 0;
        double movementTime = 0.0;
        double collisionTime = 0.0;

        while (jar >= world.dt)
        {
            jar -= world.dt;
            steps++;
            stepsThisFrame++;

            auto movementStart = Clock::now();

            // ======================================
            // PARTICLE MOVEMENT
            // ======================================
            for (auto& particle : particles)
            {
                // Update velocity.
                particle.velocity.x +=
                    particle.acceleration.x * world.dt;

                particle.velocity.y +=
                    particle.acceleration.y * world.dt;

                // Update position.
                particle.position.x +=
                    particle.velocity.x * world.dt;

                particle.position.y +=
                    particle.velocity.y * world.dt;

            }

            auto movementEnd = Clock::now();

            movementTime +=
                std::chrono::duration<double, std::milli>(
                    movementEnd - movementStart
                ).count();

            // ======================================
            // COLLISION DETECTION AND RESOLUTION
            // ======================================

            auto collisionStart = Clock::now();

            if (ENABLE_COLLISIONS)
            {
                CollisionInfo info;

                grid.clear();
                for(std::size_t i = 0; i < particles.size(); i++)
                {
                    grid.insert(i,particles[i].position);
                }

                for (int i =0; i<static_cast<int>(particles.size());i++)
                {
                    grid.getNearby(particles[i].position,nearby);

                    for(int j : nearby)
                    {
                        if(j<=i)
                            continue;

                        checks++;

                        if (
                            checkCollision(
                                particles[i],
                                particles[j],
                                info
                            )
                        )
                        {
                        collisionCount++;

                        resolvePenetration(
                            particles[i],
                            particles[j],
                            info
                        );

                        resolveCollision(
                            particles[i],
                            particles[j],
                            info
                        );
                    }
                    }
                }
            }
            for (auto& particle : particles)
            {
                
                // Right wall.
                if (particle.position.x + particle.radius
                    >= WORLD_WIDTH)
                {
                    particle.position.x =
                        WORLD_WIDTH - particle.radius;

                    particle.velocity.x =
                        -std::abs(particle.velocity.x);
                }

                // Left wall.
                if (particle.position.x - particle.radius <= 0)
                {
                    particle.position.x =
                        particle.radius;

                    particle.velocity.x =
                        std::abs(particle.velocity.x);
                }

                // Top wall.
                if (particle.position.y + particle.radius
                    >= WORLD_HEIGHT)
                {
                    particle.position.y =
                        WORLD_HEIGHT - particle.radius;

                    particle.velocity.y =
                        -std::abs(particle.velocity.y);
                }

                // Bottom wall.
                if (particle.position.y - particle.radius <= 0)
                {
                    particle.position.y =
                        particle.radius;

                    particle.velocity.y =
                        std::abs(particle.velocity.y);
                }
            }
            auto collisionEnd = Clock::now();

            collisionTime +=
                std::chrono::duration<double, std::milli>(
                    collisionEnd - collisionStart
                ).count();
        }

        if (frameCount % 100 == 0)
            std::cout << "frame " << frameCount << ", steps so far: " << steps << '\n';

        // ======================================
        // EVENT PROCESSING
        // ======================================

        auto eventStart = Clock::now();

        renderer.pollEvents();

        auto eventEnd = Clock::now();

        double eventTime =
            std::chrono::duration<double, std::milli>(
                eventEnd - eventStart
            ).count();
        
        // ======================================
        // TOTAL SIMULATION TIME
        // ======================================

        double simulationTime = movementTime + collisionTime;

        // ======================================
        // RENDER SUBMISSION
        // ======================================

        auto renderingStart = Clock::now();

        renderer.beginFrame();

        renderer.drawParticles(
            particles.data(),
            particles.size()
        );

        auto renderingEnd = Clock::now();

        double renderingTime =
            std::chrono::duration<double, std::milli>(
                renderingEnd - renderingStart
            ).count();

        // ======================================
        // FRAME PRESENTATION
        // ======================================

        auto presentationStart = Clock::now();

        renderer.endFrame();

        auto presentationEnd = Clock::now();

        double presentationTime =
            std::chrono::duration<double, std::milli>(
                presentationEnd - presentationStart
            ).count();

        // ======================================
        // TOTAL FRAME TIME
        // ======================================

        auto frameEnd = Clock::now();

        double frameTime =
            std::chrono::duration<double, std::milli>(
                frameEnd - frameStart
            ).count();

        // ======================================
        // WARMUP / MEASUREMENT
        // ======================================

        frameCount++;
        
        if (BENCHMARKMODE && frameCount > WARMUP_FRAMES)
        {
            stats.totalcollsions += collisionCount;
            stats.totalChecks += checks;
            stats.totalSteps += stepsThisFrame;

            stats.record(
                eventTime,
                simulationTime,
                collisionTime,
                renderingTime,
                presentationTime,
                frameTime
            );

            diagnostics.push_back({
                frameCount,
                collisionCount,
                movementTime,
                collisionTime,
                simulationTime,
                renderingTime,
                presentationTime,
                frameTime
            });
        }
    }

    // ==========================================
    // PRINT BENCHMARK REPORT
    // ==========================================
    if(BENCHMARKMODE)
    {
    stats.print(particles.size());
    exportDiagnostics(diagnostics, count);
    }
    // ==========================================
    // CLEANUP
    // ==========================================

    renderer.shutdown();

    std::cout
        << "\nFinished test: "
        << count << " particles\n";

    return 0;
}

// ==================================================
// MAIN
// ==================================================

int main()
{
    const int particleCounts[] = {
        1000
    };

    for (int count : particleCounts)
    {
        if (run(count) != 0)
        {
            std::cerr << "Benchmark stopped.\n";
            return -1;
        }
    }

    std::cout
        << "\nAll benchmark tests completed!\n";

    return 0;
}
