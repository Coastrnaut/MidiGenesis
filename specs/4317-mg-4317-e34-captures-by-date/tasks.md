# Tasks: The attack test compares with the newest captures and keeps the old ones

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/captures.md, quickstart.md
**Tests**: this feature is a test; its planted cases are changed copies of the stored data. Boxes are ticked from a test log or an
independent reader's report, named beside them.
**Reader's report**: closeout/reads-4317.md, sha256 76c8a6be936f156471ef46528d5e9c8b8914332e35eb04ed997de3d235498d14: second read at bec18147dc, seventh read at
a6480077de, eighth read at 7e3ddf7c02. The code of T003 to T009 and T012 is written and read; the boxes wait for a green run.

## Phase 1: Setup

- [x] T001 (reader: yes, second read) Add the captures of 2026-12-30 as tests/r6/e34/fixtures/recorded/2026-12-30-fa8b25def2/ (call-0001.json to call-0004.json, calls.json)

## Phase 2: Foundational

- [x] T002 (reader: yes, second read) In tests/r6/e34/fixtures/MANIFEST.json, a record for each new file, and the commit in the record of each old file (FR-001, FR-003; research R1)
- [ ] T003 In tests/r6/e34/test_e34.cpp, find the newest dated capture by research R3 and read it into its own inputs (FR-004): E34-A08, with the planted folder names of E34-A08P

## Phase 3: User Story 1 - The program is compared with what it does today (P1)

**Independent test**: E34-A05 and E34-A05P of the contract

- [ ] T004 [US1] In tests/r6/e34/test_e34.cpp, E34-A05 against the newest capture: the three answers in full, the command list by "every captured command still exists" (FR-005, FR-006)
- [ ] T005 [US1] In the same file, E34-A05P: the four changed or unchanged copies of the contract (FR-009)

## Phase 4: User Story 2 - The 40 stopped cases are held to their exact number and layer (P1)

**Independent test**: E34-A06, E34-A06P and E34-A07

- [ ] T006 [US2] In tests/r6/e34/test_e34.cpp, E34-A06 by the row table of data-model.md, for each arm (FR-007)
- [ ] T007 [US2] In the same file, E34-A06P: the six planted copies in each arm (FR-009)
- [ ] T008 [US2] In the same file, E34-A07: the analysis of the newest capture (FR-008)

## Phase 5: User Story 3 - The old captures stay as they are (P1)

**Independent test**: E34-A01, E34-A04 and quickstart.md step 4

- [ ] T009 [US3] Show that the five files of tests/r6/e34/fixtures/recorded/real and tools/evidence/entries/e34.cpp are unchanged, and that E34-A01 to E34-A04 pass (FR-001, FR-002, FR-010)

## Phase 6: User Story 4 - The later layers are tried again for track names (P2)

**Independent test**: `core.short_track_names` of the contract

- [x] T010 (reader: yes, eighth read) [US4] Write down by reading what the option needs (specs/4317-mg-4317-e34-captures-by-date/research.md, R5)
- [x] T011 (reader: yes, seventh read) [US4] Research answers the question of R5 (ruling 451 of 2026-12-30, ebd2f29c1b on research/paper); the answer is in specs/4317-mg-4317-e34-captures-by-date/research.md, R5 and R6
- [x] T012 (ticked 2026-12-31: gate 38, run 20261231T112840Z at 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c: core.short_track_names no. 4530 Passed, file unchanged to 71f2c8ef5f; C:/GIT/MidiGenesis-tmp/closeout/reads-low-9-fixed.md, sha256 4f17cb94c5, independent reader, read at 71f2c8ef5f, section 3) [US4] The short names with twins and planted faults in tests/cli/studio/toolsafety/short_track_names_check.cpp, registered as `core.short_track_names` in tests/cli/studio/toolsafety/toolsafety.cmake (FR-011, FR-013, SC-005)
- [x] T013 (reader: yes, seventh read) [US4] The note in docs/lab/engineering/rounds/round6/results/E-34/deviations.md, outside its generated part (FR-014, SC-007)

## Phase 7: Polish

- [x] T014 (reader: yes, second read) The new files' rows in tests/fixtures/pins-manifest.json
- [ ] T015 A build, and quickstart.md steps 1 to 3 and 5 green, log named here (SC-001; FR-012: the extended test tier before a release candidate)

## Dependencies

T001 → T002 → T003 → T004 → T005; T003 → T006 → T007, T008; T009 after T008; T010 → T011 → T012; T013 after T011; T014 after T002; T015 last.
Nothing in phases 1 to 5 runs in parallel: their checks are in one file. Smallest useful part: phases 1 to 5 with T014 and T015. Phase 6 needs none of the other phases.
