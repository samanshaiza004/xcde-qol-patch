#include "lib.hpp"

#include "xcde_qol/config.hpp"
#include "xcde_qol/offsets.hpp"
#include "xcde_qol/runtime.hpp"

namespace {

constexpr auto kConfig = xcde::qol::config::kRuntimeConfig;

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

} // namespace

extern "C" void exl_main(void* x0, void* x1) {
    (void)x0;
    (void)x1;

    exl::hook::Initialize();
    GetMeasuredDeltaHook::InstallAtOffset(xcde::qol::offsets::applet::GetMeasuredDelta);
    SetVSyncHook::InstallAtOffset(xcde::qol::offsets::dev_graph::SetVSync);
}

extern "C" NORETURN void exl_exception_entry() {
    EXL_ABORT("XCDE QoL exception handler called");
}
