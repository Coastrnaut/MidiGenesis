# Tasks: MG-004 CMake presets

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-004/`.

- [x] T001 Write scripts/check-repro.ps1 comparing two clean Release rebuilds (FR-004)
- [x] T002 Observe initial failure: mg_core.lib differed between rebuilds (red)
- [x] T003 Add STATIC_LIBRARY_OPTIONS /Brepro in cmake/MidiGenesisCompilerFlags.cmake (FR-003)
- [x] T004 Re-run reproducibility check: IDENTICAL 2/2 (green) (SC-003)
- [x] T005 Run gate with build/test/install/repro steps and record evidence (SC-001..003)

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
