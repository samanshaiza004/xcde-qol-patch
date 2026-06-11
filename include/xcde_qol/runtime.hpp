#pragma once

#include <cstdint>

namespace xcde::qol {

constexpr float kFps30 = 30.0f;
constexpr float kFps50 = 50.0f;
constexpr float kFps60 = 60.0f;
constexpr float kFps120 = 120.0f;
constexpr float kDelta30 = 1.0f / kFps30;
constexpr float kDelta50 = 1.0f / kFps50;
constexpr float kDelta60 = 1.0f / kFps60;
constexpr float kDelta120 = 1.0f / kFps120;

enum class FpsMode : std::uint8_t {
    Fixed30,
    Fixed50,
    Fixed60,
    Fixed120,
    Dynamic,
};

struct RuntimeConfig {
    FpsMode mode = FpsMode::Fixed60;
    float minFps = kFps30;
    float maxFps = kFps60;
    bool force30DuringMovies = true;
};

struct TimingDecision {
    float deltaSeconds = kDelta30;
    float framesPerSecond = kFps30;
    bool force30 = false;
};

float clampFloat(float value, float low, float high);
float deltaFromFps(float fps);
float fpsFromDelta(float delta);

bool movieManagerIsPlaying(std::uintptr_t mainBase);
bool gameControllerIsEventViewer(std::uintptr_t mainBase);
bool shouldForce30(std::uintptr_t mainBase, const RuntimeConfig& config);

TimingDecision chooseTiming(std::uintptr_t mainBase, float measuredDelta, const RuntimeConfig& config);
void setLayerFrameRate(std::uintptr_t mainBase, float fps, float deltaSeconds);

} // namespace xcde::qol
