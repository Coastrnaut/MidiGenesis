# Tasks: MGL operator guards (MG-1716)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: the three named backlog.cap_0260 tests are required by the acceptance.

## Phase 1: Setup

- [X] T001 Write tests/cli/mgl_operator_guard_mg1716.cmake (cmake_minimum_required 3.25; -DEXE -DMCP -DDIR -DCASE=ac01|ac02|ac03; each case prints `backlog.cap_0260.<case>: OK` and runs its planted fault) and register the three tests in tests/mgl/CMakeLists.txt

## Phase 2: User Story 1 - format never overwrites its source (P1)

- [X] T002 [US1] In src/cli/mgl_cli.cpp cmdFormat: when `--out` names the input file (CLI same-file helper), print `error: --out names the input file '<PLAN>'; format never overwrites the plan it reads` and return 2 before reading or writing
- [X] T003 [US1] ac01 case: a plan with a comment; `--out` with the same path, a `./` spelling and the absolute path: exit 2, the message, file bytes unchanged; `--out` a new file: exit 0; planted: the byte check applied to an overwritten copy must fail

## Phase 3: User Story 2 - patch beyond the song (P1)

- [X] T004 [US2] In src/mgl/patch.cpp applyPatches: after the unknown-track check, when `work.totalBars() > 0` and the first score bar of the patch is `>= totalBars`, fail with `mgl.patch.beyond_song` "patch bars A..B start after the last bar of the song (bar N)", path `/patches/i`, hint "patch bars within F..N"
- [X] T005 [US2] Register `mgl.patch.beyond_song` in src/mgl/diagnostic_registry.cpp (stage patch, error, always a hint) and add its seed in src/mgl/diagnostic_census.cpp
- [X] T006 [US2] ac02 case: 4-bar plan with `PATCH TRACK LEAD BAR 9`: validate exit 5 with the code and "bar 4"; planted: the patch at bar 2 exits 0, so the exit-5 check must fail on it

## Phase 4: User Story 3 - patch on an unknown track (P1)

- [X] T007 [US3] ac03 case: `PATCH TRACK NOSUCH BAR 1`: CLI validate exit 5 with mgl.patch.unknown_track naming NOSUCH; MCP mgl.validate ok false with the same code; planted: `PATCH TRACK LEAD` exits 0 and MCP ok true, so both checks must fail on it

## Phase 5: Polish

- [X] T008 Regenerate resources/mgl/diagnostics.json, its resources/MANIFEST.json digest and tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md; run `^backlog\.cap_0260\.|^core\.r6_mgl_diag_|^governance\.r6_mgl_diag_registry_fresh$` and the MGL patch tests (`mgl\..*patch|patch`); record in evidence/run.md

## Dependencies

T001 first; T002-T003 (US1), T004-T006 (US2), T007 (US3) independent stories; T008 last (needs T005).

## Implementation Strategy

US1 and US2 carry the product changes; US3 is a residual test. One commit per story.
