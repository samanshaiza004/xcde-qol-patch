#include "lib.hpp"

#include "xcde_qol/config.hpp"
#include "xcde_qol/offsets.hpp"
#include "xcde_qol/runtime.hpp"

namespace {

constexpr auto kConfig = xcde::qol::config::kRuntimeConfig;

using NvnWindowInitialize = int (*)(void* window, void* builder);
using NvnQueuePresentTexture = void (*)(void* queue, void* window, int textureIndex);
using NvnWindowAcquireTexture = int (*)(void* window, void* textureAvailableSync, void* textureIndex);
using NvnWindowSetPresentInterval = void (*)(void* window, int interval);

NvnWindowInitialize gOrigWindowInitialize = nullptr;
NvnQueuePresentTexture gOrigQueuePresentTexture = nullptr;
NvnWindowAcquireTexture gOrigWindowAcquireTexture = nullptr;
NvnWindowSetPresentInterval gOrigWindowSetPresentInterval = nullptr;
void* gLastWindow = nullptr;

template <typename T>
T* ptrAt(std::uintptr_t mainBase, std::uintptr_t offset) {
    return reinterpret_cast<T*>(mainBase + offset);
}

void applyNvnPresentInterval(void* window) {
    if constexpr (xcde::qol::config::kForceNvnPresentInterval) {
        if (window != nullptr && gOrigWindowSetPresentInterval != nullptr) {
            gOrigWindowSetPresentInterval(window, xcde::qol::config::kNvnPresentInterval);
        }
    } else {
        (void)window;
    }
}

void captureNvnWindow(void* window) {
    if constexpr (xcde::qol::config::kForceNvnPresentInterval) {
        if (window != nullptr) {
            gLastWindow = window;
            applyNvnPresentInterval(window);
        }
    } else {
        (void)window;
    }
}

extern "C" int nvnWindowInitializeHook(void* window, void* builder) {
    const int result = gOrigWindowInitialize(window, builder);
    captureNvnWindow(window);
    return result;
}

extern "C" void nvnQueuePresentTextureHook(void* queue, void* window, int textureIndex) {
    captureNvnWindow(window);
    gOrigQueuePresentTexture(queue, window, textureIndex);
}

extern "C" int nvnWindowAcquireTextureHook(void* window, void* textureAvailableSync, void* textureIndex) {
    captureNvnWindow(window);
    return gOrigWindowAcquireTexture(window, textureAvailableSync, textureIndex);
}

void installNvnPresentHooks(std::uintptr_t mainBase) {
    if constexpr (xcde::qol::config::kForceNvnPresentInterval) {
        auto* const initializeSlot = ptrAt<NvnWindowInitialize>(mainBase, xcde::qol::offsets::nvn::WindowInitialize);
        auto* const queuePresentSlot = ptrAt<NvnQueuePresentTexture>(mainBase, xcde::qol::offsets::nvn::QueuePresentTexture);
        auto* const acquireTextureSlot = ptrAt<NvnWindowAcquireTexture>(mainBase, xcde::qol::offsets::nvn::WindowAcquireTexture);
        auto* const setIntervalSlot = ptrAt<NvnWindowSetPresentInterval>(mainBase, xcde::qol::offsets::nvn::WindowSetPresentInterval);

        if (*initializeSlot != nullptr && *initializeSlot != nvnWindowInitializeHook) {
            gOrigWindowInitialize = *initializeSlot;
            *initializeSlot = nvnWindowInitializeHook;
        }

        if (*queuePresentSlot != nullptr && *queuePresentSlot != nvnQueuePresentTextureHook) {
            gOrigQueuePresentTexture = *queuePresentSlot;
            *queuePresentSlot = nvnQueuePresentTextureHook;
        }

        if (*acquireTextureSlot != nullptr && *acquireTextureSlot != nvnWindowAcquireTextureHook) {
            gOrigWindowAcquireTexture = *acquireTextureSlot;
            *acquireTextureSlot = nvnWindowAcquireTextureHook;
        }

        gOrigWindowSetPresentInterval = *setIntervalSlot;
        applyNvnPresentInterval(gLastWindow);
    } else {
        (void)mainBase;
    }
}

HOOK_DEFINE_TRAMPOLINE(GetMeasuredDeltaHook) {
    static float Callback() {
        const float measuredDelta = Orig();
        const auto mainBase = exl::util::modules::GetTargetStart();
        const auto decision = xcde::qol::chooseTiming(mainBase, measuredDelta, kConfig);

        xcde::qol::setLayerFrameRate(mainBase, decision.framesPerSecond, decision.deltaSeconds);
        return decision.deltaSeconds;
    }
};

HOOK_DEFINE_TRAMPOLINE(SetVSyncHook) {
    static void Callback(int requestedInterval) {
        if constexpr (xcde::qol::config::kForceEngineVSync) {
            (void)requestedInterval;
            Orig(xcde::qol::config::kEngineVSyncInterval);
        } else {
            Orig(requestedInterval);
        }
    }
};

HOOK_DEFINE_TRAMPOLINE(SetVariableResolutionHook) {
    static void Callback(bool enabled) {
        if constexpr (xcde::qol::config::kForceAutoReduction) {
            (void)enabled;
            Orig(true);
        } else {
            Orig(enabled);
        }
    }
};

HOOK_DEFINE_TRAMPOLINE(IsVariableResolutionHook) {
    static bool Callback() {
        if constexpr (xcde::qol::config::kForceAutoReduction) {
            return true;
        } else {
            return Orig();
        }
    }
};

HOOK_DEFINE_TRAMPOLINE(SetAutoReductionHook) {
    static void Callback(void* drMan, bool enabled) {
        if constexpr (xcde::qol::config::kForceAutoReduction) {
            (void)enabled;
            Orig(drMan, true);
        } else {
            Orig(drMan, enabled);
        }
    }
};

HOOK_DEFINE_TRAMPOLINE(IsAutoReductionHook) {
    static bool Callback(void* drMan) {
        if constexpr (xcde::qol::config::kForceAutoReduction) {
            (void)drMan;
            return true;
        } else {
            return Orig(drMan);
        }
    }
};

HOOK_DEFINE_TRAMPOLINE(NvnResolverHook) {
    static void Callback(void* getProc, void* device) {
        Orig(getProc, device);
        installNvnPresentHooks(exl::util::modules::GetTargetStart());
    }
};

} // namespace

extern "C" void exl_main(void* x0, void* x1) {
    (void)x0;
    (void)x1;

    exl::hook::Initialize();
    GetMeasuredDeltaHook::InstallAtOffset(xcde::qol::offsets::applet::GetMeasuredDelta);
    SetVSyncHook::InstallAtOffset(xcde::qol::offsets::dev_graph::SetVSync);
    if constexpr (xcde::qol::config::kForceAutoReduction) {
        SetVariableResolutionHook::InstallAtOffset(xcde::qol::offsets::drs::SetVariableResolution);
        IsVariableResolutionHook::InstallAtOffset(xcde::qol::offsets::drs::IsVariableResolution);
        SetAutoReductionHook::InstallAtOffset(xcde::qol::offsets::drs::SetAutoReduction);
        IsAutoReductionHook::InstallAtOffset(xcde::qol::offsets::drs::IsAutoReduction);
    }
    if constexpr (xcde::qol::config::kForceNvnPresentInterval) {
        NvnResolverHook::InstallAtOffset(xcde::qol::offsets::nvn::Resolver);
    }
}

extern "C" NORETURN void exl_exception_entry() {
    EXL_ABORT("XCDE QoL exception handler called");
}
