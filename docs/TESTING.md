# Testing Notes

This file records manual test results for local runtime builds. Do not include private paths, save data, logs with personal data, or game files.

## Fixed 60 Timing Test

- Build: `XCDE QoL Patch - Fixed 60 Test`
- Runtime approach: exlaunch trampoline hook on the measured-delta function.
- Timing mode: fixed `1/60` delta.
- UI/layer timing: `LayerManager+0x6C/+0x70` updated for 60 FPS.
- Present interval: validated with the existing static 60 FPS patch enabled.

Observed result:

- Game boots successfully.
- Gameplay feels correctly paced at 60 FPS.
- Cutscenes show no obvious issues.
- UI does not appear accelerated by eye.
- No crashes observed during the initial test pass.

Conclusion:

- The measured-delta hook and layer timing correction are viable for the first fixed-60 implementation.
- Next useful test targets are a dynamic 30-60 mode and/or a fixed-120 timing variant once present interval behavior is controlled or understood for the test environment.

## Dynamic 30-60 Timing Test

- Build: `XCDE QoL Patch - Dynamic 30-60 Test`
- Runtime approach: same exlaunch measured-delta trampoline hook.
- Timing mode: measured delta clamped to the 30-60 FPS range.
- UI/layer timing: `LayerManager+0x6C/+0x70` updated from the effective delta each frame.
- Present interval: intended to be tested with the existing static 60 FPS patch enabled.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Game boots successfully.
- Gameplay, UI, and cutscenes behave normally in the initial manual pass.
- No crashes observed during the initial test pass.

Conclusion:

- Dynamic 30-60 timing is viable with the measured-delta hook and per-frame layer timing update.
- The next useful validation target is either fixed 120 FPS or runtime present-interval control so the patch can stop relying on the existing static 60 FPS patch.

## Dynamic 30-60 Runtime VSync Policy Test

- Build: `XCDE QoL Patch - Dynamic 30-60 No Static 60FPS Test`
- Runtime approach: measured-delta trampoline plus `ml::DevGraph::setVSync` trampoline.
- VSync policy: force engine VSync requests through interval `1` at runtime.
- Static 60 FPS patch: should be disabled for this test.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Validated with the external static `60 FPS` patch disabled.
- Game boots successfully.
- Gameplay, UI, and cutscenes behave normally in the initial manual pass.
- No crashes observed during the initial test pass.

Conclusion:

- Runtime `ml::DevGraph::setVSync(1)` policy can replace the external static `60 FPS` patch for Dynamic 30-60 testing.
- The patch no longer needs the old pchtxt for the validated 30-60 path.

## Fixed 120 Timing Test

- Build: `XCDE QoL Patch - Fixed 120 Test`
- Runtime approach: measured-delta trampoline plus `ml::DevGraph::setVSync` trampoline.
- Timing mode: fixed `1/120` delta.
- VSync policy: force engine VSync requests through interval `1`.
- Static 60 FPS patch: should be disabled for this test.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Awaiting validation with the external static `60 FPS` patch disabled.

Observed result:

- Emulator output remained capped at 60 FPS.
- Game logic ran slowly with fixed `1/120` delta because the game was still effectively updating/presenting at 60 Hz.

Conclusion:

- Fixed `1/120` is not usable while output is capped at 60 FPS.
- A Dynamic 30-120 control build should be used to keep timing correct at 60 FPS while present/output work continues separately.

## Dynamic 30-120 Unlocked Policy Test

- Build: `XCDE QoL Patch - Dynamic 30-120 Unlocked Test`
- Runtime approach: measured-delta trampoline plus `ml::DevGraph::setVSync` trampoline.
- Timing mode: measured delta clamped to the 30-120 FPS range.
- VSync policy: force engine VSync requests through interval `0`.
- Static 60 FPS patch: should be disabled for this test.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Validated with the external static `60 FPS` patch and previous QoL test mods disabled.

Observed result:

- Game output locked to 30 FPS.

Conclusion:

- Engine VSync interval `0` is not a useful unlocked mode for XCDE in this path.
- Interval `0` appears to resolve to the game's 30/default pacing instead of allowing >60 output.
- Future >60 work needs a lower-level present-interval path than `ml::DevGraph::setVSync(0)`.

## Dynamic 30-120 Interval 1 Control Test

- Build: `XCDE QoL Patch - Dynamic 30-120 Interval1 Test`
- Runtime approach: measured-delta trampoline plus `ml::DevGraph::setVSync` trampoline.
- Timing mode: measured delta clamped to the 30-120 FPS range.
- VSync policy: force engine VSync requests through interval `1`.
- Static 60 FPS patch: should be disabled for this test.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Awaiting validation with the external static `60 FPS` patch and previous QoL test mods disabled.

## Dynamic 30-120 NVN Present Interval 0 Test

- Build: `XCDE QoL Patch - Dynamic 30-120 NVN Present0 Test`
- Runtime approach: measured-delta trampoline, `ml::DevGraph::setVSync` interval `1`, NVN resolver hook, NVN pfnc slot hooks.
- Timing mode: measured delta clamped to the 30-120 FPS range.
- Engine VSync policy: force engine VSync requests through interval `1`.
- NVN present policy: capture `NVNwindow*` and call `nvnWindowSetPresentInterval(window, 0)` through corrected slot `MAIN+0x1B694F0`.
- Static 60 FPS patch: should be disabled for this test.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Validated with the external static `60 FPS` patch and previous QoL test mods disabled.

Observed result:

- Game ran normally and did not crash.
- Output still did not exceed 60 FPS.
- The game can dip below 60 FPS in heavier scenes, with observed drops around 45 FPS.

Conclusion:

- The corrected NVN present-interval hook is stable enough for this basic test, but it does not unlock output above 60 FPS in Eden.
- Pursuing 120 FPS is not worthwhile for the current target because the game/emulator is still capped at 60 and the title can already dip below 60.
- Recommended path is Dynamic 30-60 with engine VSync interval `1`, no NVN present experiment.

## Dynamic 30-60 Stable Candidate

- Build: `XCDE QoL Patch - Dynamic 30-60 Stable`
- Runtime approach: measured-delta trampoline plus `ml::DevGraph::setVSync` trampoline.
- Timing mode: measured delta clamped to the 30-60 FPS range.
- VSync policy: force engine VSync requests through interval `1`.
- NVN present policy: disabled.
- Static 60 FPS patch: should be disabled.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Recommended active test/use candidate.

## Dynamic 30-60 Performance Test

- Build: `XCDE QoL Patch - Dynamic 30-60 Performance Test`
- Runtime approach: measured-delta trampoline plus `ml::DevGraph::setVSync` trampoline.
- Timing mode: measured delta clamped to the 30-60 FPS range.
- VSync policy: force engine VSync requests through interval `1`.
- DRS policy: force variable-resolution / auto-reduction paths on.
- NVN present policy: disabled.
- Static 60 FPS patch: should be disabled.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Validated in heavier scenes where the stable build can dip below 60 FPS.

Observed result:

- No visible blur was observed, so the forced DRS path did not obviously reduce image quality.
- Drops below 60 FPS still occurred.
- Drops subjectively felt worse in the same moments.

Conclusion:

- The forced DRS/auto-reduction policy is not beneficial for the current bottleneck.
- The drops are more likely related to Eden shader/pipeline compilation stutter than raw render resolution.
- Recommended mod remains `XCDE QoL Patch - Dynamic 30-60 Stable`.

## Eden Async Shader Test

- Build: `XCDE QoL Patch - Dynamic 30-60 Stable`
- Emulator-side change: enable asynchronous shaders for XCDE only.
- Static 60 FPS patch: should be disabled.

Status:

- Awaiting manual validation in shader-heavy areas or first-visit scenes.

## Fixed 50 Pacing Test

- Build: `XCDE QoL Patch - Fixed 50 Pacing Test`
- Runtime approach: measured-delta trampoline plus `ml::DevGraph::setVSync` trampoline.
- Timing mode: fixed `1/50` delta.
- VSync policy: force engine VSync requests through interval `1`.
- Emulator-side change: XCDE per-game speed limit should be set to about `83%` so output is near 50 FPS.
- Static 60 FPS patch: should be disabled.

Status:

- Built successfully.
- Deployed for manual Eden testing.
- Validated with only this QoL test mod enabled and Eden speed limit at about `83%`.

Observed result:

- Fixed `1/50` timing with about 50 FPS output works normally.

Conclusion:

- Constant 50 FPS does not reproduce the character jitter by itself.
- The jitter seen during drops below 60 FPS is more likely caused by uneven frametime spikes/stalls than by the game being unable to run at a non-60 timestep.
- Continue using `Dynamic 30-60 Stable` as the recommended mod and investigate emulator-side shader/pipeline stutter.
