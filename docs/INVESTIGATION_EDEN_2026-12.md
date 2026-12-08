# Eden / XCDE QoL compatibility investigation — 2026-12-07

## Scope

This investigation targets:

- Xenoblade Chronicles: Definitive Edition, title ID `0100FF500E34A000`
- Game update 1.1.2, title version `196608`
- Supported Program Build ID `92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907`
- Eden Nightly `a792d808f4-master` (2026-12-07), Windows x64, Vulkan, NVIDIA 595.97
- XCDE QoL Patch upstream `v0.1.0`

The objective was to restore the original runtime dynamic 30–60 FPS timing path,
not to substitute a static FPS cheat or an unvalidated binary patch.

## Pinned revisions

| Component | Revision / version |
|---|---|
| QoL patch upstream | `de93c4bd67e3906f61f86cc72ed0d6a637dbbe91` (`v0.1.0`) |
| Investigation fork branch | `samanshaiza004/xcde-qol-patch`, `investigate/eden-a792d808` |
| exlaunch candidate | `f698816d6e198afb0029ad5c07d55e7017a620fe` (2025-05-30) |
| devkitA64 GCC | `16.1.0-1` |
| devkitA64 binutils | `2.46.0-1` |
| devkitA64 newlib | `4.6.0.20260123-4` |
| libnx | `4.12.0-1` |
| switch-tools | `1.13.1-1` |
| make | `4.4.1-3` |
| MSYS2 Python | `3.15.2-1` |
| Eden | Nightly `a792d808f4-master` |

The published release `subsdk9` is 62,560 bytes. An unmodified build from
exlaunch `f698816` with the current devkitA64 toolchain is 62,097 bytes, so the
release binary is not byte-reproducible from the currently pinned public
revision/toolchain alone. This is recorded as a limitation, not treated as a
source failure.

## Baseline verification

The installed update was verified independently:

- Update title ID: `0100FF500E34A800`
- Update version: `196608` (1.1.2)
- Program ExeFS Build ID: `92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907`
- Program ExeFS contains: `main`, `main.npdm`, `rtld`, `sdk`, `subsdk0`

The base v0 Program Build ID observed by Eden was
`2E071B4562D6656BA316306D9401698DA5E68DE7`.

## Failure reproduction

### Original symptom

With the QoL patch enabled, the original release could crash or appear stuck on
the launching screen. Sanitized log excerpt:

```text
Loader PatchExeFS: Patching ExeFS for title_id=0100FF500E34A000
Loader PatchExeFS:     ExeFS: LayeredExeFS patches applied successfully
Frontend BootGame: Booting game: 0100FF500E34A000 | ... | 1.1.2
Debug.Emulated [exlaunch] Initializing patcher...
Debug.Emulated [exlaunch] User version: 0
HW.Memory Unmapped Read8 @ 0x0000000000000001
Core.ARM <Critical> Cannot execute instruction at unmapped address 0x00000000000000
Core.ARM Backtrace @ PC=0000000000000004
bfsw.nss ... ml::DevGraph::wkStandbyLogin()
```

### Root cause (confirmed)

Eden's `title.keys` stores the **ticket-encrypted title key**, then decrypts it
with the titlekek before using it. The local entry initially contained the
already-decrypted key. Because of that, Eden could not parse the update
Program NCA's ExeFS and silently fell back to the base v0 `main`.

Evidence before correction:

```text
Loader PatchExeFS:     ExeFS: LayeredExeFS patches applied successfully
HasNSOPatch: Querying NSO patch existence for
  build_id=2E071B4562D6656BA316306D9401698DA5E68DE7, name=main
```

There was **no** `ExeFS: Update ... applied successfully` line. The QoL hooks
therefore targeted the wrong Program image. `Hook()` returned a trampoline, but
`MAIN+0x683DF0` was not `setVSync` in the loaded image; the callback received a
garbage interval and the null/invalid path led to the PC=0 exception.

Evidence after storing the ticket-encrypted key:

```text
Loader PatchExeFS:     ExeFS: Update (v0.3.0) applied successfully
Loader PatchExeFS:     ExeFS: LayeredExeFS patches applied successfully
HasNSOPatch: Querying NSO patch existence for
  build_id=92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907, name=main
```

With the correct Program image loaded, the **unmodified original `v0.1.0`
release booted to the title screen at 60 FPS**.

### Rejected hypothesis: rebuilt exlaunch hangs in `virtmemSetup`

A minimal diagnostic exlaunch module with no game hooks was built. It logged:

- `svcGetInfo` success for Alias, Heap, ASLR and Stack regions
- `virtmemSetup` begin/done
- `InitPatcherImpl` begin/done
- `InitVersion` and relocation initialization complete
- `exl_main` reached

Therefore the exlaunch initialization path itself does not hang on Eden
`a792d808f4`. The earlier rebuilt-QoL hang was a consequence of installing hooks
against the wrong (base v0) Program image, not a `virtmemSetup` defect.

## Source-level fail-safe change

`src/exlaunch/main.cpp` now verifies the expected v1.1.2 prologues before
installing any timing hooks:

- `GetMeasuredDelta` (`MAIN+0x6E7720`)
- `SetVSync` (`MAIN+0x683DF0`)
- optional DRS/NVN hooks when compiled in

If either core timing prologue does not match, the module logs a refusal and
returns without installing any timing hooks. Game behavior remains unchanged.
Optional hooks are also prologue-guarded.

Validated fallback: with the wrong Program image selected deliberately, the
module logged:

```text
[exlaunch] Timing hooks not installed: loaded Program does not match the
supported v1.1.2 build/prologue. Game behavior is unchanged.
```

The game still booted to the title screen at approximately 31 FPS, with no
crash.

## Test matrix

| Configuration | Result |
|---|---|
| Base v0, no update, no mods | Title screen, ~31 FPS |
| v1.1.2 update only, correct title key | Title screen, ~30 FPS |
| v1.1.2 + Clear Rendering | Title screen, ~30 FPS |
| v1.1.2 + original QoL v0.1.0, wrong title key | Crash in `wkStandbyLogin`, PC=0 |
| v1.1.2 + original QoL v0.1.0, correct title key | Title screen and main menu, 60 FPS |
| v1.1.2 + guarded rebuild, correct title key | Hooks installed, title screen 60 FPS |
| v1.1.2 + guarded rebuild, wrong Program image | Hooks refused safely, ~31 FPS, no crash |
| v1.1.2 + Clear Rendering + guarded rebuild | Title screen 60 FPS |
| New Game / opening sequence | Loading at 60 FPS; opening cinematic observed at 60 FPS |

## Upstream issue #1

Upstream issue #1 reports Eden 0.2.1 with game 1.1.2, where the mod "does not
seem to work" and gameplay runs at roughly 2x speed. That is a different
symptom from the startup crash/hang reproduced here. It was not reproduced on
Eden `a792d808f4`; no conclusion is drawn from it beyond noting that it remains
open.

## Validation status and limitations

Do **not** treat this as full compatibility validation. Confirmed:

- Correct v1.1.2 Program selection
- Upstream dynamic timing module boots on current Eden
- Title screen and main menu at 60 FPS
- Fail-safe behavior when the Program prologue does not match
- Clear Rendering remains an independent `romfs` mod

Not yet fully validated:

- Combat and heavy-scene 30–60 transitions
- UI animation timing throughout gameplay
- Cutscene/movie 30 FPS policy; the opening cinematic was observed at 60 FPS
- Audio synchronization
- Save/load behavior
- Long-session frame pacing, stalls and transition hitches
- Older Eden releases; compatible historical builds were not available locally
- Byte-identical reproduction of the published `v0.1.0` binary

The opening cinematic running at 60 FPS may be either an in-engine event rather
than a movie path or a gap in the current movie-detection offsets. It needs
targeted follow-up before claiming cutscene behavior is correct.

## Deployment note (important)

For Eden, the `title.keys` entry for this update must contain the
**ticket-encrypted** title key:

```text
<update-rights-id> = <ticket-encrypted-title-key>
```

Do not store the already-decrypted key; Eden decrypts the value with the
titlekek itself. Use the key from your own legally dumped ticket. No keys are
committed to this repository.

## Reproduction

1. Install the 1.1.2 update into Eden's NAND.
2. Verify Eden's log contains both:
   - `ExeFS: Update ... applied successfully`
   - `build_id=92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907, name=main`
3. Build the QoL module with the pinned toolchain/exlaunch.
4. Install only the QoL timing mod under `load/0100FF500E34A000/`.
5. Keep Clear Rendering in its own separate mod directory.
6. Run `tools/verify-eden-baseline.ps1` against the resulting Eden log.

## Upstreaming

Preferred upstream changes:

- Prologue/build guards before hook installation (implemented here)
- Baseline verifier script
- Documentation of the encrypted-title-key requirement and the required
  `ExeFS: Update` log line

Remaining work should prioritize movie/cutscene 30 FPS validation, combat/UI
timing, audio sync, save/load and frame pacing. No proprietary game content,
keys or dumps are included in this investigation.

## Licensing

Upstream QoL patch remains Apache-2.0. This investigation preserves the
upstream `LICENSE.md`, `NOTICE.md` and attribution.
