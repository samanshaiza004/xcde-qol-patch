# Development Workflow

This repository keeps source code and research notes only. Runtime binaries and emulator load folders stay outside git.

## Current Source Layout

- `include/xcde_qol/offsets.hpp` - build-specific offsets for XCDE v1.1.2.
- `include/xcde_qol/runtime.hpp` - framework-neutral timing API.
- `src/runtime.cpp` - framework-neutral timing implementation.
- `src/exlaunch/main.cpp` - exlaunch adapter that hooks the measured-delta function.
- `tools/sync-exlaunch-project.ps1` - copies source into a local exlaunch checkout.
- `tools/deploy-eden.ps1` - copies built `main.npdm` and `subsdk9` into an Eden load directory.
- `tools/setup-devkitpro-msys2.ps1` - configures MSYS2 with devkitPro Switch packages.

## exlaunch Sync

The adapter expects an exlaunch checkout. Set `EXLAUNCH_ROOT` or pass it explicitly:

```powershell
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch>
```

The sync script supports build-time timing modes. The current recommended mode is `Dynamic30_60` with engine VSync interval `1`:

```powershell
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Dynamic30_60 -VSyncPolicy Interval1
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Fixed60
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Fixed50
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Fixed120
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Dynamic30_60
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Dynamic30_60 -VSyncPolicy Interval1 -DrsPolicy AutoReduction
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Dynamic30_120 -VSyncPolicy Interval0
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Dynamic30_120 -VSyncPolicy Interval1 -NvnPresentPolicy Interval0
```

The exlaunch adapter also installs a `ml::DevGraph::setVSync` policy hook by default. This forces engine VSync requests through interval `1`, which is intended to replace the external static 60 FPS `.pchtxt` dependency for 60 FPS and Dynamic 30-60 test builds.

Engine `-VSyncPolicy Interval0` is not a reliable unlocked mode for XCDE; testing showed it can resolve to 30/default pacing. For lower-level present interval experiments, keep engine VSync at interval `1` and use `-NvnPresentPolicy Interval0`. This patches resolved NVN pfnc slots after the NVN resolver, captures `NVNwindow*`, and reapplies `nvnWindowSetPresentInterval(window, 0)`.

For 60 FPS stabilization experiments, use `-DrsPolicy AutoReduction`. This keeps Dynamic 30-60 timing and requests variable-resolution/auto-reduction behavior so heavy scenes can trade resolution for frame rate.

The sync script copies:

- `include/xcde_qol/` to `<exlaunch>/source/program/xcde_qol/`
- `src/runtime.cpp` to `<exlaunch>/source/program/xcde_qol/runtime.cpp`
- `src/exlaunch/main.cpp` to `<exlaunch>/source/program/main.cpp`

It also updates exlaunch `config.mk` and `config.json` for Title ID `0100FF500E34A000` when those files exist.

## Build

Build from the exlaunch checkout after syncing. A Switch code-injection toolchain is required.

Expected output for Eden testing:

```text
main.npdm
subsdk9
```

## Eden Deploy

Set `EDEN_LOAD_ROOT` to the emulator's `user/load` directory or pass it explicitly:

```powershell
.\tools\deploy-eden.ps1 -ExefsSource <path-to-built-exefs> -EdenLoadRoot <path-to-user-load>
```

The deploy script writes:

```text
<user-load>/0100FF500E34A000/XCDE QoL Patch/exefs/main.npdm
<user-load>/0100FF500E34A000/XCDE QoL Patch/exefs/subsdk9
```
