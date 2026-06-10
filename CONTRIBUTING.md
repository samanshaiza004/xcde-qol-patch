# Contributing

This repository is not ready for external contributions yet, but future work should follow these rules.

## Contribution Rules

- Do not submit game dumps, keys, title content, copyrighted assets, or generated binaries.
- Keep patches source-only and reproducible from documented tooling.
- Keep build outputs outside git.
- Include the target Title ID, game version, and Build ID when documenting offsets.
- Prefer narrow, build-guarded hooks over broad static patching.
- Document any new offsets in `docs/XCDE_DynamicFPS_Knowledge.md` or a dedicated research note.

## Commit Hygiene

- Keep commits focused and reviewable.
- Separate research documentation, build-system work, and runtime hook implementation when practical.
- Do not commit private local paths, emulator user directories, or machine-specific configuration.
