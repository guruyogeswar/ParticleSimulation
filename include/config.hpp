#pragma once

// ==================================================
// CONFIGURATION
// ==================================================

constexpr int WORLD_WIDTH = 1280;
constexpr int WORLD_HEIGHT = 720;

constexpr int WARMUP_FRAMES = 120;
constexpr int MEASURED_FRAMES = 2000;

// How fast the simulation plays. 1.0 = real time.
constexpr double SIM_SPEED = 5.0;

// Set to false to benchmark without collisions.
constexpr bool ENABLE_COLLISIONS = true;

constexpr bool BENCHMARKMODE = false;
