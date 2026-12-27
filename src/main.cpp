
#include <iostream>
#include <iomanip>
#include <chrono>
#include <algorithm>
#include <numeric>
#include <vector>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <string>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "particles.hpp"
#include "randomiser.hpp"
#include "particleSystem.hpp"
#include "world.hpp"
#include "renderer.hpp"
#include "collision.hpp"
#include "spatialGrid.hpp"

using Clock = std::chrono::steady_clock;

// ==================================================
// CONFIGURATION
// ==================================================

constexpr int WORLD_WIDTH = 1280;
constexpr int WORLD_HEIGHT = 720;

constexpr int WARMUP_FRAMES = 120;
constexpr int MEASURED_FRAMES = 2000;

// Set to false to benchmark without collisions.
constexpr bool ENABLE_COLLISIONS = true;

// ==================================================
// FRAME DIAGNOSTICS
// ==================================================

struct FrameDiagnostic
{
    int frame;
    int collisionCount;

    double movementTime;
    double collisionTime;
    double simulationTime;
    double renderingTime;
    double presentationTime;
    double totalFrameTime;
};

// ==================================================
// PERFORMANCE STATISTICS
// ==================================================

struct PerformanceStats
{
    std::vector<double> eventTimes;
    std::vector<double> simulationTimes;
    std::vector<double> collisionTimes;
    std::vector<double> renderingTimes;
    std::vector<double> presentationTimes;
    std::vector<double> frameTimes;
    long long totalcollsions = 0;
    long long totalChecks = 0;

    void record(
        double events,
        double simulation,
        double collision,
        double rendering,
        double presentation,
        double frame
    )
    {
        eventTimes.push_back(events);
        simulationTimes.push_back(simulation);
        collisionTimes.push_back(collision);
        renderingTimes.push_back(rendering);
        presentationTimes.push_back(presentation);
        frameTimes.push_back(frame);
    }

    static double average(const std::vector<double>& values)
    {
        if (values.empty())
            return 0.0;

        return std::accumulate(
            values.begin(),
            values.end(),
            0.0
        ) / values.size();
    }

    static double percentile(
        std::vector<double> values,
        double percentileValue
    )
    {
        if (values.empty())
            return 0.0;

        std::sort(values.begin(), values.end());

        std::size_t index = static_cast<std::size_t>(
            std::ceil(percentileValue * values.size())
        );

        index = std::clamp(
            index,
            std::size_t(1),
            values.size()
        );

        return values[index - 1];
    }

    static void printMetric(
        const std::string& name,
        const std::vector<double>& values
    )
    {
        if (values.empty())
            return;

        double avg = average(values);

        double minValue =
            *std::min_element(values.begin(), values.end());

        double maxValue =
            *std::max_element(values.begin(), values.end());

        double p50 = percentile(values, 0.50);
        double p95 = percentile(values, 0.95);
        double p99 = percentile(values, 0.99);

        std::cout << "\n[" << name << "]\n";

        std::cout << "Average : " << avg << " ms\n";
        std::cout << "Median  : " << p50 << " ms\n";
        std::cout << "P95     : " << p95 << " ms\n";
        std::cout << "P99     : " << p99 << " ms\n";
        std::cout << "Minimum : " << minValue << " ms\n";
        std::cout << "Maximum : " << maxValue << " ms\n";
    }

    void print(std::size_t particleCount)
    {
        if (frameTimes.empty())
        {
            std::cout << "No benchmark frames recorded.\n";
            return;
        }

        double frameAverage = average(frameTimes);
        double frameP99 = percentile(frameTimes, 0.99);
        double simulationAverage = average(simulationTimes);

        std::cout
            << "\n\n==================================================\n"
            << "             BENCHMARK RESULTS\n"
            << "==================================================\n";

        std::cout
            << "Particles       : " << particleCount << '\n';

        std::cout
            << "Measured frames : " << frameTimes.size() << '\n';

        std::cout
            << "Warmup frames   : " << WARMUP_FRAMES << '\n';

        std::cout
            << "Collisions      : "
            << (ENABLE_COLLISIONS ? "Enabled" : "Disabled")
            << '\n';

        std::cout
            << "TotalCollsions  : "
            << totalcollsions
            << '\n';

        std::cout
            << "Checks per frame: "
            << totalChecks / static_cast<long long>(frameTimes.size())
            << '\n';

        std::cout
            << std::fixed
            << std::setprecision(6);

        printMetric("EVENT PROCESSING", eventTimes);
        printMetric("SIMULATION (MOVEMENT + COLLISION)", simulationTimes);
        printMetric("COLLISION PROCESSING", collisionTimes);
        printMetric("RENDER SUBMISSION (CPU)", renderingTimes);
        printMetric("FRAME PRESENTATION", presentationTimes);
        printMetric("TOTAL FRAME", frameTimes);

        std::cout << "\n[THROUGHPUT]\n";

        if (frameAverage > 0.0)
        {
            std::cout
                << "Average FPS       : "
                << 1000.0 / frameAverage << '\n';
        }

        if (frameP99 > 0.0)
        {
            std::cout
                << "Approx. 1% low FPS: "
                << 1000.0 / frameP99 << '\n';
        }

        if (particleCount > 0)
        {
            std::cout
                << "Simulation cost  : "
                << (simulationAverage * 1000000.0)
                    / particleCount
                << " ns / particle\n";
        }

        std::cout
            << "==================================================\n";
    }
};

// ==================================================
// CSV EXPORT
// ==================================================

void exportDiagnostics(
    const std::vector<FrameDiagnostic>& diagnostics,
    int particleCount
)
{
    std::string filename =
        "benchmark_" +
        std::to_string(particleCount) +
        (ENABLE_COLLISIONS ? "_collisions.csv" : "_no_collisions.csv");

    std::ofstream file(filename);

    if (!file.is_open())
    {
        std::cerr << "Failed to create diagnostic CSV.\n";
        return;
    }

    file << std::fixed << std::setprecision(6);

    file
        << "Frame,"
        << "CollisionCount,"
        << "MovementMs,"
        << "CollisionMs,"
        << "SimulationMs,"
        << "RenderingMs,"
        << "PresentationMs,"
        << "TotalFrameMs\n";

    for (const auto& d : diagnostics)
    {
        file
            << d.frame << ","
            << d.collisionCount << ","
            << d.movementTime << ","
            << d.collisionTime << ","
            << d.simulationTime << ","
            << d.renderingTime << ","
            << d.presentationTime << ","
            << d.totalFrameTime << '\n';
    }

    file.close();

    std::cout
        << "\nDiagnostics saved to "
        << filename << '\n';
}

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
        << "no of total particles in grid:" << grid.countParticles() << '\n' 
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

    while (
        !renderer.shouldClose() &&
        frameCount < totalFrames
    )
    {
        auto frameStart = Clock::now();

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
        // PARTICLE MOVEMENT
        // ======================================

        auto movementStart = Clock::now();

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

        auto movementEnd = Clock::now();

        double movementTime =
            std::chrono::duration<double, std::milli>(
                movementEnd - movementStart
            ).count();

        // ======================================
        // COLLISION DETECTION AND RESOLUTION
        // ======================================

        auto collisionStart = Clock::now();

        int collisionCount = 0;
        long long checks = 0;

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

        auto collisionEnd = Clock::now();

        double collisionTime =
            std::chrono::duration<double, std::milli>(
                collisionEnd - collisionStart
            ).count();

        // ======================================
        // TOTAL SIMULATION TIME
        // ======================================

        auto simulationEnd = Clock::now();

        double simulationTime =
            std::chrono::duration<double, std::milli>(
                simulationEnd - movementStart
            ).count();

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
        
        if (frameCount > WARMUP_FRAMES)
        {
            stats.totalcollsions += collisionCount;
            stats.totalChecks += checks;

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

    stats.print(particles.size());

    // ==========================================
    // EXPORT FRAME-BY-FRAME DATA
    // ==========================================

    exportDiagnostics(diagnostics, count);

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
