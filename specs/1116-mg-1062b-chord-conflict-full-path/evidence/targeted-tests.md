# Targeted tests: MG-1062b (slot-2, agent-ninja-release, Windows x64, 2026-12-10)

Builds through the build token, tests through the test token (cycle-time rule 2). No provider, no network.

## Build and feature run (T005, T006), build at 4bf3f1010

Build: rc 0 (the overload in `include/midigenesis/generators/edit.h` / `src/generators/edit.cpp` and the test).
Test first: the fixture calls the registry-taking overload, so it cannot compile without the seam; the seam was added
in the same commit as the test and the build is the first run.

`core.motif_continuity` (verbose): passed.
- `us2: full-path chord conflict -> regen.context_conflict: chord G at 3.4 has no tone within 6 semitones of pitch 64
  inside register [63,66]; nothing was changed; song unchanged` (event hash and project text equal before/after)
- `us2: full-path control [60,67] -> last-beat pitch 62`
- unknown strategy through the test registry: `regen.unknown_strategy`, event hash unchanged
- the existing MG-1062 cases (US1, step-level conflict, 160-run sweep, drums, US4) unchanged; `motif_continuity_check: OK`

Area run (`-j 4`, same test-token run as MG-1092b): 36 of 36 passed, including `core.motif_continuity`,
`core.region_context_standalone`, `core.variant_jobs`, `evidence.r8_kit_regen_arms`, `evidence.r8_kit_ops_parity`,
`core.regen_scope_standalone`, `core.regen_scope_oracle`, `core.regen_import_oracle`, `core.regen_undo_standalone`,
`core.selective_acceptance_standalone`, `core.edit_sync`. No `cli.*regen` test is registered; `src/cli` is untouched.

## T007 exposure check

`git grep -l test_final_beat_64`: only `tests/core_standalone/motif_continuity_check.cpp` and this feature's
data-model.md, plan.md and tasks.md. The built-in catalog, CLI, MCP, studio and MGL are untouched.

`^(governance|docs)\.`: stopped at 23 of 420 (all passed) on the lead's pause; rerun pending "builds resume".
