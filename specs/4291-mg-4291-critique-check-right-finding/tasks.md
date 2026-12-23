# Tasks: The critique check compares a sentence with the right finding (MG-4291)

**Input**: Design documents from `specs/4291-mg-4291-critique-check-right-finding/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/located-facts.md

**Tests**: asked for by the ledger row; they are written before the code.

**A box is ticked only from a log of a build or a test run. Nothing of this was built when the tasks were written.**

## Phase 1: Setup

- [ ] T001 New test program with the modes `core`, `mcp` and `studio`, registered as core.critique_right_finding, mcp.critique_right_finding and core.studio_critique_right_finding, tests/r6/critique/check/right_finding_check.cpp and tests/cli/studio/critique/critique.cmake
- [ ] T002 A made-up song of 8 bars with the sections A and B and the tracks LEAD and BASS; the test first makes sure that it has two findings of one measure in B, a finding over both sections, and two tracks with one measure over the same bars, tests/r6/critique/check/right_finding_check.cpp

## Phase 2: Foundational

- [ ] T003 First bar (from 1), last bar (included) and track in a located fact, at the end of the struct with defaults, include/midigenesis/orchestration/critique_check_match.h
- [ ] T004 Findings keep bars and track when they become facts (FR-001), src/orchestration/critique_check_guard.cpp

## Phase 3: User Story 1 - A true sentence about bars is supported (P1)

**Goal**: 0 rejected of the critic's own sentences.

**Independent Test**: one sentence for each finding of the song of T002, in three wordings.

- [ ] T005 [US1] Test: every finding, plain, with its track, and in the critic's own text: all supported, each with the right finding as its source; red on main, tests/r6/critique/check/right_finding_check.cpp
- [ ] T006 [US1] Test: planted facts: two findings of one measure in one section; one finding across two sections; a song without sections; two sections with one name, tests/r6/critique/check/right_finding_check.cpp
- [ ] T007 [US1] Choose the fact by its place, then by its value (FR-002, FR-003, FR-004), src/orchestration/critique_check_match.cpp
- [ ] T008 [US1] Remove the reordering before the matcher, src/orchestration/critique_check_guard.cpp

## Phase 4: User Story 2 - A wrong place is not supported (P1)

**Goal**: 0 supported of the moved sentences.

**Independent Test**: the sentences of T005 moved to bars without that finding.

- [ ] T009 [US2] Test: every sentence moved: none supported, reason `locator`; the value of one bar said for another bar with a finding: `number`; a whole-track value for one bar: `locator`; the value of one track said for the other: not supported (FR-006), tests/r6/critique/check/right_finding_check.cpp
- [ ] T010 [US2] Test: a word that is no track name ("the BASS track is") rejects nothing, tests/r6/critique/check/right_finding_check.cpp

## Phase 5: User Story 3 - The marks on a model's comment follow the same rule (P1)

**Goal**: true comments stay unmarked, a wrong place is marked.

**Independent Test**: a stand-in for the model.

- [ ] T011 [US3] Test: the critic with a scripted model: true sentences without marks, one moved sentence with its mark, no text removed; the claims of a proposed change and the consistency check's own sentences follow the same rule (FR-010), tests/r6/critique/check/right_finding_check.cpp
- [ ] T012 [US3] Test on the person's way: `studio critique run --provider local:qwen` with the stand-in: the recorded report holds a comment with all findings and no mark, tests/cli/studio/critique/critique_check.cpp
- [ ] T013 [US3] Test: `studio critique check --project` through the command: 0 contradicted; the printed facts given back with --facts give the same labels (FR-008), tests/r6/critique/check/right_finding_check.cpp

- [ ] T024 [US3] Test: a new report with a checked comment names checker version 2, one without a comment has none, and a stored report without a version is shown as it was stored (FR-014), tests/r6/critique/check/right_finding_check.cpp and tests/cli/studio/critique/critique_check.cpp
- [ ] T025 [US3] The version in the critic report (FR-014), include/midigenesis/orchestration/critique_check_guard.h and src/orchestration/independent_critic.cpp

## Phase 6: User Story 4 - A sentence that names only a section (P2)

**Goal**: any finding in the section counts.

**Independent Test**: two findings in one section, sentences without bars.

- [ ] T014 [US4] Test: both values supported, a third value `number`, a finding across two sections not found by one section's name, section and bars must both fit (FR-005), tests/r6/critique/check/right_finding_check.cpp

## Phase 7: Polish

- [ ] T015 Printed and given facts carry `first_bar`, `last_bar` and `track` (FR-008), src/orchestration/critique_check_guard.cpp and src/orchestration/critique_check_match.cpp
- [ ] T016 The source of a sentence names the finding's own bars, with tests for one bar, several bars and a finding beyond its section (FR-009), src/orchestration/critique_evidence.cpp and tests/r6/critique/check/right_finding_check.cpp
- [ ] T017 The MCP tool accepts the three members: bars 1 to 100000, track up to 128 characters; test through the server, src/mcp/tools/critique_check_tools.cpp and tests/r6/critique/check/right_finding_check.cpp
- [ ] T018 The three lists that follow the tool's input, tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json and tests/ai/boundary/free-text-fields.tsv
- [ ] T019 Facts with bars through the executable, tests/r6/critique/check/critique_sources.cmake
- [ ] T020 [P] How the place of a sentence is compared (FR-013) and what the version of the checker means (FR-014), docs/cli/README.md
- [ ] T021 Planted faults as patches, each with the test that must fail: section instead of bars, first fact instead of the fitting one, track ignored, bars dropped from the printed facts, C:/GIT/MidiGenesis-tmp/spec-handover/planted-4291-*.patch
- [ ] T022 Old tests of the area stay green, the frozen 600 statements among them (FR-012) and the ones that list and show stored critiques (FR-011), tests/r6/critique/matcher/matcher_check.cpp and tests/r6/critique/check/critique_evidence_check.cpp
- [ ] T023 Product guards with `ctest --preset agent-ninja-product`, tests/gate_scope.cmake

## Dependencies & Execution Order

- T001 and T002 first; then the tests T005, T006, T009 to T014, which are red on main; then T003, T004, T007 and T008.
- T015 before T013 and T017 can be green. T018 follows T017.
- T021 to T023 need a build.

## Parallel Example

T020 touches another file than all others.

## Implementation Strategy

Stories 1, 2 and 4 are one rule in one function and come together. Story 3 needs no code of its own; its tests show that the callers use the rule.
