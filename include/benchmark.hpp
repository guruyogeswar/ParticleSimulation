#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

#include "config.hpp"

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
    long long totalSteps = 0;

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
            << "Checks per step : "
            << (totalSteps > 0 ? totalChecks / totalSteps : 0)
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

inline void exportDiagnostics(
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
