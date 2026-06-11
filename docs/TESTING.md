# Testing Notes

This file records the current manual testing status for local runtime builds. Do not include private paths, save data, logs with personal data, or game files.

## Current Recommendation

- Recommended mod: `XCDE QoL Patch - Dynamic 30-60 Stable`.
- Static `60 FPS` pchtxt: disabled.
- Other QoL timing test mods: disabled unless explicitly testing them.
- Timing mode: measured delta clamped to 30-60 FPS.
- Engine VSync policy: force `ml::DevGraph::setVSync(1)` at runtime.
- NVN present policy: disabled.
- DRS forcing: disabled.

Validated behavior:

- Boots successfully.
- Gameplay, UI, and cutscenes behave normally in the initial manual passes.
- Runtime VSync interval `1` replaces the old static `60 FPS` pchtxt for the validated 30-60 path.

## Key Findings

- 120 FPS is not an active target. Fixed `1/120` ran slow when output stayed capped at 60 FPS, engine interval `0` locked to 30 FPS, and direct NVN present interval `0` did not unlock output above 60 FPS in Eden.
- Constant 50 FPS works normally when paired with an emulator speed limit around 83%. This suggests character jitter during drops below 60 FPS is caused by uneven frametime spikes/stalls, not by the game being unable to run at a non-60 timestep.
- Forced DRS/auto-reduction did not improve drops below 60 FPS and subjectively made those moments feel worse. It is not recommended for the current bottleneck.
- Asynchronous shader compilation appears okay overall and remains an emulator-side mitigation to prefer over DRS forcing for shader/pipeline stutter.

## Optional Diagnostic Builds

- `XCDE QoL Patch - Fixed 50 Pacing Test`: use only for pacing diagnosis with Eden speed limit near 83%.
- `XCDE QoL Patch - Dynamic 30-60 Performance Test`: deprecated; forced DRS/auto-reduction was not beneficial.
