# Building

Build instructions are TBD until the runtime patch framework and toolchain are selected.

The expected direction is an exlaunch-style LayeredExeFS package. exlaunch projects typically build a `subsdk` module and deploy it with `main.npdm` under an `exefs/` mod folder. User code normally lives under the program/source side of the exlaunch project, while the final deployable files stay out of git.

Expected future requirements:

- A Switch homebrew/code-injection toolchain suitable for LayeredExeFS runtime patches.
- A build process that outputs a runtime `subsdk` and compatible metadata files outside git.
- A local emulator or hardware test setup with legally obtained game files.

On Windows, `tools/setup-devkitpro-msys2.ps1` can configure an existing MSYS2 installation with devkitPro repositories and install the Switch development packages.

Generated files such as `subsdk*`, `*.nso`, `*.nro`, `*.npdm`, mod package folders, and local emulator load directories should not be committed.

## Current Local Status

- No toolchain is required to read or edit the current source files.
- A Switch code-injection toolchain is still required before producing runtime binaries.
- `make`, `DEVKITPRO`, `DEVKITARM`, and `aarch64-none-elf-gcc` must be available before the exlaunch build can run.
- The source in `include/` and `src/` is framework-neutral logic intended to be called from a later exlaunch/Skyline adapter.

## Expected Future Output

```text
<mod-output>/exefs/main.npdm
<mod-output>/exefs/subsdk9
```

Keep this output outside the repository or under an ignored build/package directory.
