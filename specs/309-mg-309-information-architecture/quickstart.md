# Quickstart: MG-309 validation

1. `python -I scripts/ux_gui_inventory.py` → lists named objects, `0 errors`.
2. `python -I scripts/ux_capability_check.py` → `capability map: ... 0 orphans, 0 stale, 0 defects`.
3. `python -I tests/scripts/test_ux_capability_check.py` → all seeded defects detected.
4. Native: `cmake --preset windows-msvc`, then `ctest --preset windows-msvc-release -R "^ux\.capability"`; core-only preset likewise.
5. Read `docs/round3/ux/information-architecture.md`: five workspaces, two levels, header, shared-state rule, sources cited.
