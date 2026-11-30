# Tasks: MG-002 Native toolchain

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-002/`.

- [x] T001 Write ABI policy test cases (MSVC ok, MinGW/32-bit/old fail, non-standard warn) in tests/cmake/abi_check_test.cmake (FR-003)
- [x] T002 Write hygiene test for personal paths in tests/cmake/repo_hygiene_test.cmake (FR-004)
- [x] T003 Implement mg_check_qt_abi in cmake/MidiGenesisAbiCheck.cmake and use it from cmake/MidiGenesisQt.cmake (FR-003)
- [x] T004 Implement scripts/preflight.ps1 with vswhere discovery and JSON output (FR-001, FR-002)
- [x] T005 Add windows-msvc-vs2022 presets in CMakePresets.json (FR-006)
- [x] T006 Prove hygiene test detects injected violations in a scratch tree (FR-004 negative)
- [x] T007 Run gate (preflight, configure, build, test) and record evidence (SC-001..004)

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
