#include "xcde_qol/runtime.hpp"

#include "xcde_qol/offsets.hpp"

namespace xcde::qol {
namespace {

template <typename T>
T read(std::uintptr_t address) {
    return *reinterpret_cast<volatile T*>(address);
}

template <typename T>
void write(std::uintptr_t address, T value) {
    *reinterpret_cast<volatile T*>(address) = value;
}

std::uintptr_t readPtr(std::uintptr_t address) {
    return read<std::uintptr_t>(address);
}

std::uintptr_t currentDocument(std::uintptr_t mainBase) {
    const auto cell = readPtr(mainBase + offsets::document::GlobalDocumentCell);
    if (cell == 0) {
        return 0;
    }

    return readPtr(cell);
}

std::uintptr_t currentGameController(std::uintptr_t mainBase) {
    const auto doc = currentDocument(mainBase);
    if (doc == 0) {
        return 0;
    }

    const auto docRoot = readPtr(doc);
    if (docRoot == 0) {
        return 0;
    }

    return readPtr(docRoot + offsets::document::GameControllerFromRoot);
}

} // namespace

float clampFloat(float value, float low, float high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

float deltaFromFps(float fps) {
    if (fps <= 0.0f) {
        return kDelta30;
    }
    return 1.0f / fps;
}

float fpsFromDelta(float delta) {
    if (delta <= 0.0f) {
        return kFps30;
    }
    return 1.0f / delta;
}

bool movieManagerIsPlaying(std::uintptr_t mainBase) {
    const auto doc = currentDocument(mainBase);
    if (doc == 0) {
        return false;
    }

    auto getMovieManager = reinterpret_cast<std::uintptr_t (*)(std::uintptr_t*)>(
        mainBase + offsets::document::GetMovieManager);

    auto docRef = doc;
    const auto movieMgr = getMovieManager(&docRef);
    if (movieMgr == 0) {
        return false;
    }

    if (readPtr(movieMgr + offsets::movie::InternalPlayer) == 0) {
        return false;
    }

    auto isPlaying = reinterpret_cast<bool (*)(std::uintptr_t)>(
        mainBase + offsets::movie::MovieManagerIsPlaying);
    return isPlaying(movieMgr);
}

bool gameControllerIsEventViewer(std::uintptr_t mainBase) {
    const auto gameController = currentGameController(mainBase);
    if (gameController == 0) {
        return false;
    }

    const auto flags = read<std::uint8_t>(gameController + offsets::game_controller::EventViewerFlag);
    return ((flags >> 1) & 1U) != 0;
}

bool shouldForce30(std::uintptr_t mainBase, const RuntimeConfig& config) {
    if (!config.force30DuringMovies) {
        return false;
    }

    return movieManagerIsPlaying(mainBase) || gameControllerIsEventViewer(mainBase);
}

TimingDecision chooseTiming(std::uintptr_t mainBase, float measuredDelta, const RuntimeConfig& config) {
    TimingDecision decision{};
    decision.force30 = shouldForce30(mainBase, config);

    if (decision.force30 || config.mode == FpsMode::Fixed30) {
        decision.deltaSeconds = kDelta30;
    } else if (config.mode == FpsMode::Fixed50) {
        decision.deltaSeconds = kDelta50;
    } else if (config.mode == FpsMode::Fixed60) {
        decision.deltaSeconds = kDelta60;
    } else if (config.mode == FpsMode::Fixed120) {
        decision.deltaSeconds = kDelta120;
    } else {
        const auto minDelta = deltaFromFps(config.maxFps);
        const auto maxDelta = deltaFromFps(config.minFps);
        decision.deltaSeconds = clampFloat(measuredDelta, minDelta, maxDelta);
    }

    decision.framesPerSecond = fpsFromDelta(decision.deltaSeconds);
    return decision;
}

void setLayerFrameRate(std::uintptr_t mainBase, float fps, float deltaSeconds) {
    const auto cell = readPtr(mainBase + offsets::layer::ManagerCell);
    if (cell == 0) {
        return;
    }

    const auto manager = readPtr(cell);
    if (manager == 0) {
        return;
    }

    write<float>(manager + offsets::layer::ManagerFrameRate, fps);
    write<float>(manager + offsets::layer::ManagerInvFrameRate, deltaSeconds);
}

} // namespace xcde::qol
