# Tasks: MG-291 Quality release gate

**Input**: `specs/291-mg-291-quality-release-gate/` (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Create docs/release/ and register `core.quality_probe`, `governance.quality_gate` (check with `--build-dir ${CMAKE_BINARY_DIR} --config $<CONFIG> --probe $<TARGET_FILE:quality_probe>`) and `governance.quality_gate_negative` in tests/CMakeLists.txt (FR-007)

## Phase 2: Foundational (red phase)

- [X] T002 Write tests/scripts/test_quality_gate.py tamper cases on temp copies of the report: owner criterion set to "pass"; criterion removed; static result edited; recorded run missing a registered test; technical verdict inconsistent; release status other than "research preview"; good-music claim "permitted"; plus a scan test proving a temp file containing the assembled term is detected and that scripts/quality_gate.py itself contains no term (FR-006, FR-007, SC-003, SC-004)
- [X] T003 Write tests/tools/quality_probe.cpp (prints `{"metrics": M, "role_profiles": R}` and `quality_probe: OK`)
- [X] T004 Build and run the new tests before scripts/quality_gate.py exists; save to .autonomy/evidence/MG-291/red-phase-build.log

## Phase 3: User Story 1 - one honest gate run (P1)

**Goal**: run mode writes the report. **Independent test**: report lists T01..T11 and H1, H2, O1..O4 with verdicts.

- [X] T005 [US1] Implement scripts/quality_gate.py static scans (forbidden wording from fragments over tracked text files and commit messages; secrets: key-shaped strings, credential file names, never opening the local key file) and `scan` mode (FR-006, FR-009)
- [X] T006 [US1] Implement `run` mode: ctest JUnit run (excluding `^governance\.quality_gate`) or `--junit`, probe, criteria T01..T11 per plan table, owner criteria H1, H2, O1..O4 (`status` in {`blocked`, `owner review`}), verdicts (`technical_gate` pass iff every criterion passes; `release_status` = `research preview`; `good_music_claim` = `not permitted`), limitations incl. open backlog items, JSON + markdown writers (FR-001..FR-005, FR-008)
- [X] T007 [US1] Run a full Release test run through `run` and commit docs/release/quality-gate.json and docs/release/quality-gate.md (SC-001, SC-005)

## Phase 4: User Story 2 - committed report stays honest and fresh (P1)

**Goal**: check mode. **Independent test**: `governance.quality_gate` passes; negatives rejected.

- [X] T008 [US2] Implement `check` mode: schema, ids exactly once, owner criteria never pass, verdict consistency, static recomputation equality, registered tests (`ctest -N --show-only=json-v1`) all present in the recorded run (FR-007, SC-002, SC-003)
- [X] T009 [US2] Run `governance.quality_gate`, `governance.quality_gate_negative`, `core.quality_probe` green

## Phase 5: User Story 3 - minimum human evidence (P2)

- [X] T010 [US3] Write the minimum listening and usability evidence (from spec clarifications, preregistration v1/v2) into the report's `minimum_human_evidence` and the markdown summary, citing S033, S041, S042, S087 (FR-008)

## Phase 6: Polish

- [X] T011 Verify: configure, Debug and Release builds (-j 16, /W4 /WX), Release ctest `-R "quality|benchmark|metrics|protocol|governance"`, core-only build and `core` tests; save to .autonomy/evidence/MG-291/feature-check.log; `scan` reports 0 hits
- [X] T012 Commit `feat(mg-291): ...` with evidence (no attribution trailers)

## Dependencies

T001 -> T002/T003 [P] -> T004 -> T005 -> T006 -> T008 -> T010 -> T007 (final report after all criteria code) -> T009 -> T011 -> T012.

## Parallel examples

- T002 (Python negatives) and T003 (C++ probe) touch different files.

## Implementation strategy

MVP = run + check with the static scans; then the full recorded run and the human-evidence section.

## Amendment (lead, 2026-11-30)

- [x] T900 Report H1/H2 as `not required` per owner decision; allow that status only for them
- [x] T901 Run the stale-test and live-probe checks only in the release check, not in the default CTest
