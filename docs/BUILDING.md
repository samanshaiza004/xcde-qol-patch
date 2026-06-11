# Building

This repository stores source code and research notes only. Generated LayeredExeFS packages and emulator load folders must stay outside git.

## Requirements

- A local exlaunch checkout.
- MSYS2/devkitPro Switch toolchain with `make`, `DEVKITPRO`, `DEVKITARM`, and `aarch64-none-elf-gcc` available.
- A local emulator or hardware test setup with legally obtained game files.

On Windows, `tools/setup-devkitpro-msys2.ps1` can configure an existing MSYS2 installation with devkitPro repositories and install the Switch development packages.

## Build Flow

Sync this repository into a local exlaunch checkout:

```powershell
.\tools\sync-exlaunch-project.ps1 -ExlaunchRoot <path-to-exlaunch> -Mode Dynamic30_60 -VSyncPolicy Interval1
```

Then build from the exlaunch checkout using its normal `make` workflow.

## Output

```text
<mod-output>/exefs/main.npdm
<mod-output>/exefs/subsdk9
```

Keep this output outside the repository or under an ignored build/package directory.

Generated files such as `subsdk*`, `*.nso`, `*.nro`, `*.npdm`, mod package folders, and local emulator load directories should not be committed.

## Release Packaging

After building, package the deployable ExeFS directory for GitHub Releases:

```powershell
.\tools\package-release.ps1 -ExefsSource <path-to-built-exefs> -Version v0.1.0
```

The generated zip is written under the ignored `release/` directory and should be uploaded as a GitHub Release asset, not committed.
