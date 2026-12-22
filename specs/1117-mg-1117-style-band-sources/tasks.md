# Tasks: MG-1117 Style-band sources (F43-D3)

**Input**: specs/1117-mg-1117-style-band-sources/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: after the experiments end; MG-1099 and MG-1116 recorded.

## Phase 1: Setup

- [x] T001 On the base commit run `mg_repo_check style-band-sources`; save stdout plus a final `exit=<code>` line to tests/repo_check/fixtures/style-band-sources/base-output.txt
- [x] T002 Copy docs/lab/paper/evidence/literature/C13.json, C15.json, C16.json byte-unchanged to tests/fixtures/style-bands/literature/; write pins.json (`schema mg.style_band_lit_pins.v1`, exactly 3 entries `{ name, commit: <base 40 hex>, path, sha256: <64 hex> }`, names unique); add `tests/fixtures/style-bands/literature/** -text` to .gitattributes (FR-009)

## Phase 2: Foundational

- [x] T003 Tests first: add `governance.r8_style_band_pinned` in tests/repo_check/batches/mg-866-claims.cmake (temporary root copy without docs/lab/paper/evidence/literature/ gives base-output.txt; a planted mismatched copy exits 2 naming the file and pin commit); add the base-output compare to `governance.r6_style_band_sources`

## Phase 3: User Story 1 - Same result (P1)

- [x] T004 [US1] In tools/repo_check/checks/style_band_sources.cpp change `loadLit` to read tests/fixtures/style-bands/literature/ and verify each sha256 against pins.json (mismatch or missing -> `InputError`, exit 2); update the header comment
- [X] T005 [US1] Run `governance.r6_style_band_sources` -> pass with output equal to base-output.txt _[passed 2026-12-22, slot-1; output equals base-output.txt (checked by governance.r8_style_band_pinned)]_

## Phase 4: User Story 2 - No working-tree read (P1)

- [X] T006 [US2] Run `governance.r8_style_band_pinned` -> pass _[passed 2026-12-22, slot-1]_

## Phase 5: User Story 3 - Self-test intact (P2)

- [X] T007 [US3] Confirm the self-test mutates the fixture-loaded copies and all 7 mutations are detected (no `SELF-TEST FAIL` line) _[self-test runs first in governance.r6_style_band_sources; passed 2026-12-22, slot-1]_

## Phase 6: Polish

- [X] T008 Targeted tests: feature tests, `^(governance|docs)\.`, tests/repo_check suite; tell research the C13/C15/C16 working files no longer have an engineering reader _[feature tests passed 2026-12-22, slot-1; ^(governance|docs) left to the gate (owner decision 96); research note in the hand-back]_

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T005) -> US2 (T006) -> US3 (T007) -> T008.

## Implementation strategy

MVP: US1 (same result from the copies); US2 and US3 prove independence from the working tree and self-test strength.

## Phase 7: Convergence

- [X] T009 Register `governance.r6_style_band_sources` (`mg_repo_check style-band-sources`, self-test first) again; Phase 2 D3 (cf1b87619f) retired it from tests/repo_check/batches/mg-866-claims.cmake while the feature was pending per SC-001, SC-003 (missing) _[tests/repo_check/batches/mg-1117.cmake; passed 2026-12-22, slot-1]_
- [X] T010 Register `governance.r8_style_band_pinned` (tests/repo_check/style_band_pinned.cmake, still present) again and list both names in tests/gate_scope.cmake MG_GATE_GOVERNANCE per SC-002, US2 (missing) _[tests/repo_check/batches/mg-1117.cmake, both names in MG_GATE_GOVERNANCE; passed 2026-12-22, slot-1]_
