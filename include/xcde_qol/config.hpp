#pragma once

#include "xcde_qol/runtime.hpp"

namespace xcde::qol::config {

// Build-time mode selector used by the exlaunch adapter. Override with one of:
// -DXCDE_QOL_MODE_FIXED_30
// -DXCDE_QOL_MODE_FIXED_50
// -DXCDE_QOL_MODE_FIXED_60
// -DXCDE_QOL_MODE_FIXED_120
// -DXCDE_QOL_MODE_DYNAMIC_30_60
// -DXCDE_QOL_MODE_DYNAMIC_30_120
#if defined(XCDE_QOL_MODE_FIXED_30)
constexpr FpsMode kMode = FpsMode::Fixed30;
constexpr float kMinFps = kFps30;
constexpr float kMaxFps = kFps30;
#elif defined(XCDE_QOL_MODE_FIXED_50)
constexpr FpsMode kMode = FpsMode::Fixed50;
constexpr float kMinFps = kFps50;
constexpr float kMaxFps = kFps50;
#elif defined(XCDE_QOL_MODE_FIXED_120)
constexpr FpsMode kMode = FpsMode::Fixed120;
constexpr float kMinFps = kFps30;
constexpr float kMaxFps = kFps120;
#elif defined(XCDE_QOL_MODE_DYNAMIC_30_60)
constexpr FpsMode kMode = FpsMode::Dynamic;
constexpr float kMinFps = kFps30;
constexpr float kMaxFps = kFps60;
#elif defined(XCDE_QOL_MODE_DYNAMIC_30_120)
constexpr FpsMode kMode = FpsMode::Dynamic;
constexpr float kMinFps = kFps30;
constexpr float kMaxFps = kFps120;
#else
constexpr FpsMode kMode = FpsMode::Fixed60;
constexpr float kMinFps = kFps30;
constexpr float kMaxFps = kFps60;
#endif

#if defined(XCDE_QOL_DISABLE_FORCE_30)
constexpr bool kForce30DuringMovies = false;
#else
constexpr bool kForce30DuringMovies = true;
#endif

#if defined(XCDE_QOL_DISABLE_VSYNC_POLICY)
constexpr bool kForceEngineVSync = false;
constexpr int kEngineVSyncInterval = 1;
#elif defined(XCDE_QOL_VSYNC_INTERVAL_0)
constexpr bool kForceEngineVSync = true;
constexpr int kEngineVSyncInterval = 0;
#elif defined(XCDE_QOL_VSYNC_INTERVAL_2)
constexpr bool kForceEngineVSync = true;
constexpr int kEngineVSyncInterval = 2;
#else
constexpr bool kForceEngineVSync = true;
constexpr int kEngineVSyncInterval = 1;
#endif

#if defined(XCDE_QOL_ENABLE_NVN_PRESENT_POLICY)
constexpr bool kForceNvnPresentInterval = true;
#else
constexpr bool kForceNvnPresentInterval = false;
#endif

#if defined(XCDE_QOL_NVN_PRESENT_INTERVAL_1)
constexpr int kNvnPresentInterval = 1;
#elif defined(XCDE_QOL_NVN_PRESENT_INTERVAL_2)
constexpr int kNvnPresentInterval = 2;
#else
constexpr int kNvnPresentInterval = 0;
#endif

#if defined(XCDE_QOL_FORCE_AUTO_REDUCTION)
constexpr bool kForceAutoReduction = true;
#else
constexpr bool kForceAutoReduction = false;
#endif

constexpr RuntimeConfig kRuntimeConfig{
    kMode,
    kMinFps,
    kMaxFps,
    kForce30DuringMovies,
};

} // namespace xcde::qol::config
