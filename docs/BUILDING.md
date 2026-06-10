# Building

Build instructions are TBD until the runtime patch framework and toolchain are selected.

Expected future requirements:

- A Switch homebrew/code-injection toolchain suitable for LayeredExeFS runtime patches.
- A build process that outputs a runtime `subsdk` and compatible metadata files outside git.
- A local emulator or hardware test setup with legally obtained game files.

Generated files such as `subsdk*`, `*.nso`, `*.nro`, `*.npdm`, mod package folders, and local emulator load directories should not be committed.
