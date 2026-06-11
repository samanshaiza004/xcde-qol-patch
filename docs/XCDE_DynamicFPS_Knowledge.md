# XCDE Dynamic FPS Research Knowledge

This document records reverse-engineering knowledge for Xenoblade Chronicles Definitive Edition v1.1.2.

## Scope And Target

- Game: Xenoblade Chronicles Definitive Edition.
- Title ID: `0100FF500E34A000`.
- Version: `1.1.2`.
- Build ID: `92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907`.
- Main executable: `exefs/main`.

## Extracted NSO Facts

- `main` format: `NSO0`.
- Original file size: `10446029` bytes.
- Decompressed image size: `20923848` bytes / `0x13F45C8`.
- Segment map:
  - `.text`: memory `0x0`, decompressed size `0xB314E0`, compressed offset `0x101`, compressed size `0x657FB1`.
  - `.rodata`: memory `0xB32000`, decompressed size `0x850D30`, compressed offset `0x6580B2`, compressed size `0x39CA82`.
  - `.data`: memory `0x1383000`, decompressed size `0x715C8`, compressed offset `0x9F4B34`, compressed size `0x1999`.

All offsets in this document are `MAIN+offset` unless stated otherwise.

## Existing 60 FPS Patch

Relevant contents:

```text
@nsobid-92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907
@flag print_values
@flag offset_shift 0x100
00683E04 00008052
```

Original instruction at `MAIN+0x683E04`:

```asm
00683DF0: adrp x8, #0x13ef000
00683DF4: ldr  x8, [x8, #0xcd0]
00683DF8: adrp x9, #0x13ef000
00683DFC: ldr  x9, [x9, #0xd00]
00683E00: ldr  w10, [x8]
00683E04: str  w0, [x8]
00683E08: str  w10, [x9]
00683E0C: ret
```

Patch bytes `00008052` are AArch64 little-endian `mov w0, #0`. This does not force the global value to `0`; it replaces the store and therefore skips writing the requested interval to the current interval slot.

Current interpretation: the public 60 FPS patch is a static VSync/present-interval state patch. It is not a real timestep or Dynamic FPS implementation.

## VSync And Present Interval

### Engine VSync State

`ml::DevGraph::getVSync` at `MAIN+0x683010`:

```asm
0x683010: adrp x8, #0x13ef000
0x683014: ldr  x8, [x8, #0xcd0]
0x683018: ldr  w0, [x8]
0x68301C: ret
```

`ml::DevGraph::setVSync` at `MAIN+0x683DF0`:

```asm
0x683DF0: adrp x8, #0x13ef000
0x683DF4: ldr  x8, [x8, #0xcd0]
0x683DF8: adrp x9, #0x13ef000
0x683DFC: ldr  x9, [x9, #0xd00]
0x683E00: ldr  w10, [x8]
0x683E04: str  w0, [x8]
0x683E08: str  w10, [x9]
0x683E0C: ret
```

Important globals:

- `MAIN+0x13EFCD0`: pointer to current interval storage.
- `MAIN+0x13EFD00`: pointer to previous/shadow interval storage.
- `MAIN+0x13EFBA8`: singleton pointer cell; the object field `+0x314` also stores an interval-like value.

Object field getter defaults to `2` when object is missing:

```asm
0x683F14: adrp x8, #0x13ef000
0x683F18: ldr  x8, [x8, #0xba8]
0x683F1C: ldr  x8, [x8]
0x683F20: cbz  x8, #0x683f4c
0x683F24: ldr  w19, [x8, #0x314]
0x683F4C: mov  w19, #2
```

The object field is initialized to `2`:

```asm
0x681EC8: mov w9, #2
0x681ECC: str w9, [x19, #0x314]
```

Per-frame current-vs-previous interval check:

```asm
0x68406C: adrp x9, #0x13ef000
0x684070: adrp x8, #0x13ef000
0x684074: ldr  x9, [x9, #0xcd0]
0x684078: ldr  x8, [x8, #0xd00]
0x68407C: ldr  w9, [x9]
0x684080: ldr  w10, [x8]
0x684084: cmp  w9, w10
0x684088: b.eq #0x684090
0x68408C: str  w9, [x8]
0x684090: bl   #0x6b6e00
```

### Value Meaning

- `2`: likely 30 FPS / present interval 2. This is the game default.
- `1`: likely 60 FPS / present interval 1.
- `0`: likely NVN immediate/unlocked, but engine timing code treats `0` specially as `2.0` in several places. It is not a clean unlocked mode by itself.

Timing math examples that convert `0` to `2.0`:

```asm
0x682FF8: cmp   w19, #0
0x682FFC: fcsel s1, s2, s1, eq   ; if interval == 0, use 2.0
```

```asm
0x683078: cmp   w20, #0
0x68307C: fcsel s1, s2, s1, eq
```

### NVN Function Pointers

NVN functions are resolved dynamically. Important pointer storage:

- `MAIN+0x1B69450`: `nvnQueuePresentTexture`.
- `MAIN+0x1B69480`: `nvnWindowBuilderSetPresentInterval`.
- `MAIN+0x1B694C0`: `nvnWindowInitialize`.
- `MAIN+0x1B694D8`: `nvnWindowAcquireTexture`.
- `MAIN+0x1B694E0`: `nvnWindowGetNativeWindow`.
- `MAIN+0x1B694E8`: `nvnWindowGetPresentInterval`.
- `MAIN+0x1B694F0`: `nvnWindowSetPresentInterval`.

The live setter to control an existing window is `MAIN+0x1B694F0`. Earlier notes that identified `MAIN+0x1B694E8` as the setter were incorrect; `MAIN+0x1B694E8` is the getter.

Writing only engine globals is not reliable once the window is live. Runtime control requires the live `NVNwindow*` plus `nvnWindowSetPresentInterval(window, interval)` through `MAIN+0x1B694F0`.

Additional import metadata references:

```text
MAIN+0xC3B4C0: r_off=0x13F36B0, addend=0x1B694E0 ; nvnWindowGetNativeWindow pointer-table cell
MAIN+0xC3B4D8: r_off=0x13F36B8, addend=0x1B694E8 ; nvnWindowGetPresentInterval pointer-table cell
MAIN+0xC3B4F0: r_off=0x13F36C0, addend=0x1B694F0 ; nvnWindowSetPresentInterval pointer-table cell
```

The NVN resolver is at `MAIN+0xB2B520`. It calls a get-proc function, then stores returned function pointers into the `pfnc_` slots. Setter resolution:

```asm
MAIN+0xB2BDF0: adrp x1, #0x1189000
MAIN+0xB2BDF4: add  x1, x1, #0xcc5    ; "nvnWindowSetPresentInterval"
MAIN+0xB2BDF8: mov  x0, x20
MAIN+0xB2BDFC: blr  x19                ; get proc
MAIN+0xB2BE00: adrp x8, #0x13f3000
MAIN+0xB2BE04: ldr  x8, [x8, #0x6c0]  ; -> MAIN+0x13F36C0 -> &pfnc setter
MAIN+0xB2BE08: str  x0, [x8]          ; *(MAIN+0x1B694F0) = resolved setter
```

Direct non-resolver game calls to `nvnWindowSetPresentInterval` and `nvnWindowBuilderSetPresentInterval` were not found in the current scan. Hooking the setter slot alone will not capture normal game calls because the game does not appear to call it after resolution.

Concrete `NVNwindow*` capture points:

- `MAIN+0x1B694C0` (`nvnWindowInitialize`): `x0 = NVNwindow*`.
- `MAIN+0x1B69450` (`nvnQueuePresentTexture`): `x1 = NVNwindow*`.
- `MAIN+0x1B694D8` (`nvnWindowAcquireTexture`): `x0 = NVNwindow*`.

Graphics/display singleton candidate:

- `MAIN+0x13DCC20`: stable graphics/display singleton cell used by wrapper functions around `MAIN+0x686EB0` and nearby code.
- Static analysis did not confirm a safe `NVNwindow*` field inside this singleton.
- Do not hardcode a guessed `NVNwindow*` offset from this object without runtime validation.

Potential future NVN strategy:

```cpp
using NvnWindowSetPresentInterval = void (*)(void* window, int interval);
using NvnWindowGetPresentInterval = int (*)(void* window);

// Hook MAIN+0xB2B520, call the original resolver, then patch pfnc slots.
// Capture NVNwindow* through initialize/acquire/present slots, then reapply
// the desired interval through *(main + 0x1B694F0).
```

Current practical strategy for 60 FPS / Dynamic 30-60 validation is a runtime hook on `ml::DevGraph::setVSync(int)` at `MAIN+0x683DF0` that forwards `Orig(1)`. This mirrors the useful effect of the old static 60 FPS patch without editing the main NSO.

## UpdateInfo Timing

`fw::UpdateInfo` layout:

```cpp
struct UpdateInfo {
    uint32_t targetFpsOrStepCount; // +0x00, initialized to 30
    float fixedDelta;              // +0x04, initialized to 1/30
    float deltaSeconds;            // +0x08, produced each frame
    float deltaScale;              // +0x0C, deltaSeconds / fixedDelta
    uint32_t flagsOrPauseMode;     // +0x10, low byte used by pause/special paths
};
```

Root `UpdateInfo` lives at `Applet+0x218`:

- `Applet+0x218`: target value, initialized to `30`.
- `Applet+0x21C`: fixed/base delta, initialized to `1/30`.
- `Applet+0x220`: produced `deltaSeconds`.
- `Applet+0x224`: produced `deltaScale`.
- `Applet+0x204` bit 2: fixed-deltatime mode.

Constructor evidence:

```asm
MAIN+0x01EB20: mov  w9, #0x8889
MAIN+0x01EB24: movk w9, #0x3d08, lsl #16 ; 1/30
MAIN+0x01EB2C: dup  v0.2s, w9
MAIN+0x01EB38: mov  w8, #0x1e
MAIN+0x01EB3C: str  w8, [x19, #0x218]
MAIN+0x01EB48: str  d0, [x8]             ; +0x21C and +0x220 = 1/30
MAIN+0x01EB50: str  w8, [x19, #0x224]    ; +0x224 = 1.0
```

### Main Timing Producer

`MAIN+0x1F7C0` is `applet::GameApplet::update(fw::Document const&, fw::UpdateInfo const&)`.

Function bounds: `MAIN+0x1F7C0` through `MAIN+0x1FA2C`; next function starts at `MAIN+0x1FA30`.

`x0` is the GameApplet/Applet object pointer on entry and is copied to `x19`.

Core instructions:

```asm
MAIN+0x01F7D0: ldrb    w8, [x0, #0x204]
MAIN+0x01F7D4: mov     x19, x0
MAIN+0x01F7D8: tbnz    w8, #2, #0x1f7f4
MAIN+0x01F7DC: bl      #0x6e7720
MAIN+0x01F7E0: ldr     s1, [x19, #0x21c]
MAIN+0x01F7E4: fadd    s2, s1, s1
MAIN+0x01F7E8: fcmp    s0, s2
MAIN+0x01F7EC: fcsel   s0, s0, s2, mi
MAIN+0x01F7F0: b       #0x1f7fc
MAIN+0x01F7F4: ldr     s1, [x19, #0x21c]
MAIN+0x01F7F8: mov     v0.16b, v1.16b
MAIN+0x01F7FC: str     s0, [x19, #0x220]
MAIN+0x01F800: fdiv    s0, s0, s1
MAIN+0x01F804: ldr     w8, [x19, #0x200]
MAIN+0x01F808: cmp     w8, #8
MAIN+0x01F80C: str     s0, [x19, #0x224]
MAIN+0x01F810: b.hi    #0x1fa20
```

Behavior:

- If fixed-deltatime bit is set, it skips measured delta and forces `deltaSeconds = fixedDelta`.
- Otherwise it calls `MAIN+0x6E7720` to get measured seconds.
- It clamps measured delta to a maximum of `2 * fixedDelta`.
- It writes `deltaSeconds` to `Applet+0x220`.
- It computes `deltaScale = deltaSeconds / fixedDelta` and writes it to `Applet+0x224`.

### Measured Delta Source

`MAIN+0x6E7720`:

```asm
MAIN+0x6E7720: adrp x8, #0x13f0000
MAIN+0x6E7724: ldr  x8, [x8, #0x3e0]
MAIN+0x6E7728: ldr  x8, [x8]
MAIN+0x6E772C: cbz  x8, #0x6e7738
MAIN+0x6E7730: ldr  s0, [x8, #0x2034]
MAIN+0x6E7734: ret
MAIN+0x6E7738: fmov s0, wzr
MAIN+0x6E773C: ret
```

It returns `globalTimerObject+0x2034` as a float in seconds, or `0.0f` if the global object is null. It applies no conversion or clamp locally. It has only one direct call in the image: `MAIN+0x1F7DC`.

### Timing Hook Candidates

Candidate hook: replace/call-hook `MAIN+0x1F7DC`.

Original instruction:

```asm
MAIN+0x1F7DC: bl #0x6E7720
```

Advantages:

- Fixed-deltatime path skips this call, so fixed mode remains intact.
- Original clamp remains intact.
- Original stores to `Applet+0x220/+0x224` remain consistent.
- Hook only needs to return a float in `s0`.

Alternative hook: `MAIN+0x1F7FC` before `str s0, [x19,#0x220]`, but it must avoid overriding fixed mode and must return to `MAIN+0x1F800`.

Avoid hooking after `MAIN+0x1F808` unless condition flags for `b.hi` are preserved.

## Framework And GameController Timing Flow

`FrameworkUpdater::updateStd` at `MAIN+0x69E00` copies root `Applet+0x218` to stack and applies framework speed/pause logic.

Important fields:

- `FrameworkController+0x08`: global speed scalar for `deltaSeconds` and `deltaScale`.
- `FrameworkController+0x90 bit0/bit1`: pause/special update behavior. Pause paths can zero `+0x08/+0x0C` and set flags.

`FrameworkUpdater::updateLayer` at `MAIN+0x6A210` clones/scales `UpdateInfo` per layer.

GameController caches current UpdateInfo:

- `GameController+0xA4`: cached `UpdateInfo+0x00`.
- `GameController+0xAC`: cached `deltaSeconds`.
- `GameController+0xB0`: cached `deltaScale`.
- `GameController+0xB4`: cached flags.

`GameController::getLayerUpdateInfo` at `MAIN+0x12C2C0` applies gameplay layer products from `GameController+0x0C/+0x14/+0x1C/+0x24` to `deltaSeconds` and `deltaScale`.

Do not blindly overwrite after pause logic, because pause/special paths intentionally zero deltas.

## ControlInfo Gameplay Speed Modifiers

`game::ControlInfo::setLayerSpeed(GameLayer layer, LayerSpeedIdx idx, float speed)` at `MAIN+0x12D4C0` stores per-layer factors and recomputes products.

Storage:

- `ControlInfo+0x00`: pointer to owning `GameController`.
- `ControlInfo+0x08 + layer*0x14 + idx*4`: five float speed factors per layer.
- Factors initialize to `1.0f` in constructor `MAIN+0x12CD50`.
- Products are written to `GameController+0x0C/+0x14/+0x1C/+0x24` for layers 0..3.
- Gates live at `GameController+0x10/+0x18/+0x20/+0x28`.

Product formula:

```cpp
factor = ControlInfo + 0x08 + layer * 0x14;
product[layer] = factor[0] * factor[1] * factor[2] * factor[3] * factor[4];
GameController[0x0C + layer * 8] = product[layer];
```

Known meanings:

- `GameLayer 0`: main gameplay/battle/actor update layer.
- `GameLayer 1`: secondary gameplay/HUD/vision presentation layer.
- `GameLayer 2`: Vision effect layer.
- `GameLayer 3`: exists but had no direct `setLayerSpeed` caller in the scan.
- `LayerSpeedIdx 0`: menu/full-screen pause factor.
- `LayerSpeedIdx 1`: Vision/cutscene/slowdown factor.
- `LayerSpeedIdx 2`: Vision teach/tutorial factor.
- `LayerSpeedIdx 3`: Chain Attack/Nopon battle factor.
- `LayerSpeedIdx 4`: SuddenCommu/QTE factor.

Conclusion: `ControlInfo` products are authoritative gameplay speed modifiers. Replacing individual factors would likely break game-authored slow/stop states.

## UI And Layer Animation Timing

UI/layer animation has its own timing state, separate from `fw::UpdateInfo`.

Important global:

- `MAIN+0x13E5530`: indirect singleton cell.
- `cell = *(MAIN+0x13E5530)`.
- `LayerManager* mgr = *cell`.

Important fields:

- `LayerManager+0x6C`: FPS value, initialized to `30.0`.
- `LayerManager+0x70`: reciprocal FPS, initialized to `1/30`.
- `LayerManager+0x80`: additional layer/act scale, initialized to `1.0`; do not overwrite.

Setter functions:

```asm
MAIN+0x89A610: fmov s1, #1.0
MAIN+0x89A614: fdiv s1, s1, s0
MAIN+0x89A618: adrp x8, #0x13e5000
MAIN+0x89A61C: ldr  x8, [x8, #0x530]
MAIN+0x89A620: ldr  x8, [x8]
MAIN+0x89A624: stp  s0, s1, [x8, #0x6c]
MAIN+0x89A628: ret
```

`LayerActBase::getActFrameRate` returns:

```cpp
mgr[0x70] * mgr[0x80] * act[0x218]
```

There are many inline consumers that directly read `LayerManager+0x70/+0x80`, so patching only `LayerActBase::getActFrameRate` is insufficient. The shared manager fields are the minimal target.

When effective FPS/delta changes, the shared manager fields are the central correction point:

```cpp
*(float *)(mgr + 0x6C) = effectiveFps;
*(float *)(mgr + 0x70) = effectiveDelta;
```

or call `MAIN+0x89A610` with `s0 = effectiveFps`.

## Cutscene And Movie Force-30 Detection

Useful force-30 predicate:

```cpp
force30 = movieManagerIsPlaying() || gameControllerIsEventViewer();
```

MovieManager access:

- `MAIN+0x13EE040`: document global access path.
- `MAIN+0x20F80`: `fw::Document::getMovieManager() const`.
- `MAIN+0x4F6C0`: `fw::MovieManager::isPlaying()`.
- `movieMgr+0x18`: internal movie/player pointer; check before calling wrapper.

Plugin-safe sketch:

```cpp
bool movieManagerIsPlaying(uintptr_t main) {
    uint64_t docSlotPtr = *(volatile uint64_t *)(main + 0x13EE040);
    if (!docSlotPtr) return false;
    uint64_t doc = *(volatile uint64_t *)docSlotPtr;
    if (!doc) return false;
    uint64_t docRef = doc;
    auto getMovieManager = (uint64_t (*)(uint64_t *))(main + 0x20F80);
    uint64_t movieMgr = getMovieManager(&docRef);
    if (!movieMgr) return false;
    if (!*(volatile uint64_t *)(movieMgr + 0x18)) return false;
    return ((bool (*)(uint64_t))(main + 0x4F6C0))(movieMgr);
}
```

GameController event viewer flag:

- `MAIN+0x12C8C0`: `game::GameController::isEventViewer() const`.
- Implementation: `return (*(uint8_t *)(gameController+0x213) >> 1) & 1;`.

GameController access path:

```cpp
uint64_t docSlotPtr = *(uint64_t *)(main + 0x13EE040);
uint64_t doc = docSlotPtr ? *(uint64_t *)docSlotPtr : 0;
uint64_t docRoot = doc ? *(uint64_t *)doc : 0;
uint64_t gameController = docRoot ? *(uint64_t *)(docRoot + 0x680) : 0;
bool eventViewer = gameController && (((*(uint8_t *)(gameController + 0x213)) >> 1) & 1);
```

`game::RtmEvtManager::isEventViewer` at `MAIN+0x5A0250` is a stub returning false and should not be used.

## Dynamic Resolution Scaling

XCDE auto DRS appears to be driven by GPU timestamp/frame timing, not the CPU gameplay delta path.

Important functions:

- `MAIN+0x596E0`: `fw::RenderParam::setVariableResolution(bool)`.
- `MAIN+0x59720`: `fw::RenderParam::isVariableResolution()`.
- `MAIN+0x761350`: `ml::DrMan::setAutoReduction(bool)`.
- `MAIN+0x761360`: `ml::DrMan::isAutoReduction() const`.
- `MAIN+0x73A6A0`: auto-reduction controller update.
- `MAIN+0x7FFC30`: applies DRS scale.
- `MAIN+0x706D50`: `grlib::CGLibManager::getGpuTimeStamp() const`.

Useful fields:

- `ml::DrMan+0x990`: auto-reduction controller pointer.
- `ml::DrMan+0x1A0`: current render/DRS parameter block pointer.
- Param `+0x1092`: reduction enabled byte.
- Param `+0x10A0/+0x10A4`: current/applied reduction scale X/Y.
- Auto `+0x00`: auto reduction enabled byte.
- Auto `+0x20/+0x24`: calculated auto scale X/Y.

Static pchtxt knobs exist to force variable resolution/auto-reduction, but DRS was not validated as necessary for Dynamic FPS timing.
