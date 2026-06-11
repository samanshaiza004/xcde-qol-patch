# XCDE QoL Patch

Runtime patch research and implementation for Xenoblade Chronicles Definitive Edition v1.1.2.

## Target

- Game: Xenoblade Chronicles Definitive Edition
- Title ID: `0100FF500E34A000`
- Version: `1.1.2`
- Build ID: `92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907`
- Primary runtime target: Eden emulator with LayeredExeFS support

See `docs/XCDE_DynamicFPS_Knowledge.md` for the current research base and offsets.

## Repository Layout

```text
docs/      Reverse-engineering notes and current test status
include/   Shared headers for runtime patch code
src/       Runtime patch source and exlaunch adapter
tools/     Local toolchain, sync, and deploy helper scripts
patches/   Optional static validation patches
```

## Runtime Target

The runtime format is a LayeredExeFS code-injection package that provides `exefs/main.npdm` and a `subsdk` module. The current adapter targets exlaunch and is synced into a local exlaunch checkout with `tools/sync-exlaunch-project.ps1`.

## Legal / Content Policy

- This repository must not contain game dumps, keys, title content, copyrighted assets, or generated game binaries.
- Users are expected to provide their own legally obtained game files for local testing.
- Research notes may document offsets, symbols, and patch behavior, but not redistribute Nintendo/Monolith Soft code or assets.
- Generated mod packages should stay outside git. Source-only validation files, such as reviewed `.pchtxt` patches, may be committed under `patches/`.

## Safety Rules

- Do not commit game dumps, keys, NSP/NSZ/XCI/NCA files, or generated binaries.
- Do not modify extracted game files in place.
- Keep build outputs and local test packages out of git.
- Keep runtime test packages reversible by installing/removing a separate Eden mod folder.

## Development Status

Current recommended build: Dynamic 30-60 with runtime engine VSync interval `1`.

120 FPS experiments are not an active target: output remained capped at 60 FPS in Eden, and the game can already dip below 60 FPS in heavier scenes. Current work focuses on stabilizing 60 FPS, including DRS/auto-reduction performance tests.

See `docs/TESTING.md` for the current recommended configuration and summarized experiment results.
