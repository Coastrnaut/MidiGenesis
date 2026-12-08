# Tasks: Migrate E34, E35, E36, E41, E46 and E65 to the CLI with equivalence proofs (MG-949)

**Input**: spec.md, plan.md, research.md (X1-X8), data-model.md, contracts/entries-m8.md
**Tests**: required by the spec (FR-008, FR-009): one equivalence harness and its failing-verdict guard per entry, the
old test on the oracle export.
**Order**: entry by entry, E34, E35, E36, E41, E65, E46 (lead instruction 2026-12-08), one commit per entry, so the group
can be split at an entry boundary. After E34+E35 and after E36+E41: merge origin/main, run that slice's tests plus
`^(governance|docs)\.`, send the lead a progress note.

## Phase 1: Setup

- [x] T001 Oracle export fixture `evidence.r7_oracle_m8` at 6e8d4b0bd81a80f8a7fb41328415fbc746e38094 for `scripts/experiments` in tests/evidence/entries/m8/CMakeLists.txt, included from tests/evidence/entries/CMakeLists.txt
- [x] T002 Shared C++ helpers (truthiness, catalog ids, object builder, not_estimable, text run file, ordered dict) in tools/evidence/entries/m8common.h and tools/evidence/entries/m8common.cpp, added to tools/evidence/CMakeLists.txt
- [x] T003 Shared harness helpers (oracle loading, two simulated contexts, describe census, override refusals, result check, failure paths, source check, failing-verdict plant) in tests/r6/runner/entry_m8.py
- [x] T004 One honesty-reasons entry for the six harnesses in tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [x] T005 Registration pattern for each entry: declaration in tools/evidence/entries/entry.h, allEntries() line in tools/evidence/entries/entry.cpp, source in tools/evidence/CMakeLists.txt, `research.r7_equiv_eNN`, `_failing_verdict` and the oracle wiring of `research.r6_eNN` in tests/evidence/entries/m8/CMakeLists.txt

## Phase 3: User Story 1 - E34 injection containment (P1)

**Independent test**: `research.r7_equiv_e34` and `research.r6_e34` pass.

- [x] T006 [US1] E34 analysis (catalog gate, three arm reports, tallies, cases.jsonl, outcome) in tools/evidence/entries/e34.cpp
- [x] T007 [US1] E34 step list in scripts/experiments/e34/analysis.py (50-120 lines)
- [x] T008 [US1] Old test load path to the oracle in tests/r6/e34/test_e34.py
- [x] T009 [US1] Harness (every planted case of the old test, failure paths, describe census, real built-in corpus capture) in tests/r6/e34/test_e34_entry.py
- [x] T010 [US1] Equivalence record docs/lab/engineering/rounds/round7/equivalence/e34.md

## Phase 4: User Story 2 - E35 schema fuzz census (P1)

**Independent test**: `research.r7_equiv_e35` and `research.r6_e35` pass.

- [x] T011 [US2] E35 analysis (census, coverage, C37 cells, per-class/per-path rows with Wilson, disagreements, three run files, outcome) in tools/evidence/entries/e35.cpp
- [x] T012 [US2] E35 step list in scripts/experiments/e35/analysis.py
- [x] T013 [US2] Old test load path in tests/r6/e35/test_e35.py
- [x] T014 [US2] Harness (planted cases, failure paths, describe, S real fuzz at seed 11 PER_TOOL 5) in tests/r6/e35/test_e35_entry.py
- [x] T015 [US2] Equivalence record docs/lab/engineering/rounds/round7/equivalence/e35.md
- [x] T016 Slice 1: merge origin/main, run the E34/E35 tests and `^(governance|docs)\.`, progress note to the lead

## Phase 5: User Story 3 - E36 tool-safety census (P1)

**Independent test**: `research.r7_equiv_e36` and `research.r6_e36` pass.

- [x] T017 [US3] E36 analysis (probes per seed, completeness, roles, cases, false trips, determinism, cases.json) in tools/evidence/entries/e36.cpp
- [x] T018 [US3] E36 step list in scripts/experiments/e36/analysis.py
- [x] T019 [US3] Old test load path in tests/r6/e36/test_e36.py
- [x] T020 [US3] Harness (planted cases, failure paths, describe, S real probes at seeds 11-13) in tests/r6/e36/test_e36_entry.py
- [x] T021 [US3] Equivalence record docs/lab/engineering/rounds/round7/equivalence/e36.md

## Phase 6: User Story 4 - E41 metamorphic census (P1)

**Independent test**: `research.r7_equiv_e41` and `research.r6_e41` pass.

- [x] T022 [US4] E41 analysis (census and canary, states, tallies, verdict tables, rule of three, pairs.json) in tools/evidence/entries/e41.cpp
- [x] T023 [US4] E41 step list in scripts/experiments/e41/analysis.py
- [x] T024 [US4] Old test load path in tests/r6/e41/test_e41.py
- [x] T025 [US4] Harness (planted cases, failure paths, describe, S real census at seed 11 with 20 cases) in tests/r6/e41/test_e41_entry.py
- [x] T026 [US4] Equivalence record docs/lab/engineering/rounds/round7/equivalence/e41.md
- [x] T027 Slice 2: merge origin/main, run the E36/E41 tests and `^(governance|docs)\.`, progress note to the lead

## Phase 7: User Story 5 - E65 preset check (P1)

**Independent test**: `research.r7_equiv_e65` and `research.r6_e65` pass.

- [x] T028 [US5] E65 analysis (probe, cells, table, below-default, per-preset.json, outcome) in tools/evidence/entries/e65.cpp
- [x] T029 [US5] E65 step list with the probe/cell/adherence loop and the re-targeted brief files in scripts/experiments/e65/analysis.py
- [x] T030 [US5] Old test load path in tests/r6/e65/test_e65.py
- [x] T031 [US5] Harness (planted cases, failure paths, describe, D real run with stand-in songs and sidecars, PRESET_LIMIT 1) in tests/r6/e65/test_e65_entry.py
- [x] T032 [US5] Equivalence record docs/lab/engineering/rounds/round7/equivalence/e65.md

## Phase 8: User Story 6 - E46 performance scaling (P2)

**Independent test**: `research.r7_equiv_e46` and `research.r6_e46` pass.

- [x] T033 [US6] E46 analysis (void reasons, slopes, shares, repeat ratios, census files, cells.tsv) in tools/evidence/entries/e46.cpp
- [x] T034 [US6] E46 step list in scripts/experiments/e46/analysis.py
- [x] T035 [US6] Old test load path in tests/r6/e46/test_e46.py
- [x] T036 [US6] Harness (planted 35-cell reports byte for byte, failure paths, describe, smoke-grid real run structure only) in tests/r6/e46/test_e46_entry.py
- [x] T037 [US6] Equivalence record docs/lab/engineering/rounds/round7/equivalence/e46.md

## Phase 9: Polish (User Story 7 evidence)

- [x] T038 [US7] `python -I scripts/experiments/freeze.py --check` prints `frozen: OK`; the freeze line in each record
- [x] T039 Final merge of origin/main (keep every side's entries in the shared files), rebuild, targeted tests (feature, `^(governance|docs)\.`, `^evidence\.|^research\.r7_`), report

## Dependencies

T001-T005 before every story; stories in the order US1, US2, US3, US4, US5, US6 (one agent, one branch); each story's
T analysis before its step list, harness and record; T016 after US2, T027 after US4; T038-T039 last.

## Parallel opportunities

The six stories touch disjoint files except the registration lines (T005); if the group is split later, each story is
one branch.

## Implementation strategy

MVP is US1 (E34) with the shared setup; each further story is an independent increment committed on its own.

## Phase 10: Convergence

- [x] T040 Label the E46 bounded real run as class D (row E46: D and P) in tests/r6/e46/test_e46_entry.py and docs/lab/engineering/rounds/round7/equivalence/e46.md per FR-012 (partial)
