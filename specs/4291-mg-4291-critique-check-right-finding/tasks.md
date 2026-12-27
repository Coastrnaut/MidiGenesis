# Tasks: The critique check compares a sentence with the right finding (MG-4291)

**Input**: Design documents from `specs/4291-mg-4291-critique-check-right-finding/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/located-facts.md

**Tests**: asked for by the ledger row; they are written before the code.

**A box is ticked only from a log of a build or a test run. Nothing of this was built when the tasks were written.**

## Phase 1: Setup

- [X] T001 New test program with the modes `core`, `mcp` and `studio`, registered as core.critique_right_finding, mcp.critique_right_finding and core.studio_critique_right_finding, tests/r6/critique/check/right_finding_check.cpp and tests/cli/studio/critique/critique.cmake **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, mcp.critique_right_finding #3359, core.studio_critique_right_finding #3360 passed (T005's red-on-main half not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T002 A made-up song of 8 bars with the sections A and B and the tracks LEAD and BASS; the test first makes sure that it has two findings of one measure in B, a finding over both sections, and two tracks with one measure over the same bars, tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, mcp.critique_right_finding #3359, core.studio_critique_right_finding #3360 passed (T005's red-on-main half not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 2: Foundational

- [X] T003 First bar (from 1), last bar (included) and track in a located fact, at the end of the struct with defaults, include/midigenesis/orchestration/critique_check_match.h **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, mcp.critique_right_finding #3359, core.studio_critique_right_finding #3360 passed (T005's red-on-main half not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T004 Findings keep bars and track when they become facts (FR-001), src/orchestration/critique_check_guard.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, mcp.critique_right_finding #3359, core.studio_critique_right_finding #3360 passed (T005's red-on-main half not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 3: User Story 1 - A true sentence about bars is supported (P1)

**Goal**: 0 rejected of the critic's own sentences.

**Independent Test**: one sentence for each finding of the song of T002, in three wordings.

- [X] T005 [US1] Test: every finding, plain, with its track, and in the critic's own text: all supported, each with the right finding as its source; red on main, tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, mcp.critique_right_finding #3359, core.studio_critique_right_finding #3360 passed (T005's red-on-main half not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T006 [US1] Test: planted facts: two findings of one measure in one section; one finding across two sections; a song without sections; two sections with one name, tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, mcp.critique_right_finding #3359, core.studio_critique_right_finding #3360 passed (T005's red-on-main half not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T007 [US1] Choose the fact by its place, then by its value (FR-002, FR-003, FR-004), src/orchestration/critique_check_match.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, mcp.critique_right_finding #3359, core.studio_critique_right_finding #3360 passed (T005's red-on-main half not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T008 [US1] Remove the reordering before the matcher, src/orchestration/critique_check_guard.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, mcp.critique_right_finding #3359, core.studio_critique_right_finding #3360 passed (T005's red-on-main half not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 4: User Story 2 - A wrong place is not supported (P1)

**Goal**: 0 supported of the moved sentences.

**Independent Test**: the sentences of T005 moved to bars without that finding.

- [X] T009 [US2] Test: every sentence moved: none supported, reason `locator`; the value of one bar said for another bar with a finding: `number`; a whole-track value for one bar: `locator`; the value of one track said for the other: not supported (FR-006), tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T010 [US2] Test: a word that is no track name ("the BASS track is") rejects nothing, tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 5: User Story 3 - The marks on a model's comment follow the same rule (P1)

**Goal**: true comments stay unmarked, a wrong place is marked.

**Independent Test**: a stand-in for the model.

- [X] T011 [US3] Test: the critic with a scripted model: true sentences without marks, one moved sentence with its mark, no text removed; the claims of a proposed change and the consistency check's own sentences follow the same rule (FR-010), tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 (commentCases) and core.studio_critique_right_finding #3360 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T012 [US3] Test on the person's way: `studio critique run --provider local:qwen` with the stand-in: the recorded report holds a comment with all findings and no mark, tests/cli/studio/critique/critique_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.studio_critique_local_qwen #3356 and cli.studio_critique.local_qwen #3357 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T013 [US3] Test: `studio critique check --project` through the command: 0 contradicted; the printed facts given back with --facts give the same labels (FR-008), tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.studio_critique_right_finding #3360 and mcp.critique_right_finding #3359 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

- [X] T024 [US3] Test: a new report with a checked comment names checker version 2, one without a comment has none, and a stored report without a version is shown as it was stored (FR-014), tests/r6/critique/check/right_finding_check.cpp and tests/cli/studio/critique/critique_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 (commentCases) and core.studio_critique_right_finding #3360 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T025 [US3] The version in the critic report (FR-014), include/midigenesis/orchestration/critique_check_guard.h and src/orchestration/independent_critic.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 (commentCases) and core.studio_critique_right_finding #3360 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 6: User Story 4 - A sentence that names only a section (P2)

**Goal**: any finding in the section counts.

**Independent Test**: two findings in one section, sentences without bars.

- [X] T014 [US4] Test: both values supported, a third value `number`, a finding across two sections not found by one section's name, section and bars must both fit (FR-005), tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 7: Polish

- [X] T015 Printed and given facts carry `first_bar`, `last_bar` and `track` (FR-008), src/orchestration/critique_check_guard.cpp and src/orchestration/critique_check_match.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.studio_critique_right_finding #3360 and mcp.critique_right_finding #3359 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T016 The source of a sentence names the finding's own bars, with tests for one bar, several bars and a finding beyond its section (FR-009), src/orchestration/critique_evidence.cpp and tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T017 The MCP tool accepts the three members: bars 1 to 100000, track up to 128 characters; test through the server, src/mcp/tools/critique_check_tools.cpp and tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.studio_critique_right_finding #3360 and mcp.critique_right_finding #3359 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T018 The three lists that follow the tool's input, tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json and tests/ai/boundary/free-text-fields.tsv **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: mcp.tool_catalog_current #701, cli.r6_toolsafety_audit #3289, ai.untrusted_text_boundary #3302 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T019 Facts with bars through the executable, tests/r6/critique/check/critique_sources.cmake **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.studio_critique_sources #3039 and mcp.critique_sources #3129 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T020 [P] How the place of a sentence is compared (FR-013) and what the version of the checker means (FR-014), docs/cli/README.md **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/cli/README.md:3794-3808
- [X] T021 (2026-12-24, red logs in MidiGenesis-tmp/spec-handover/4291-plants-run-2026-12-24/: section-only B13, first-fact B01, track-ignored B16, bars-not-printed B04, each fails core.critique_right_finding or the studio/MCP critique tests) Planted faults as patches, each with the test that must fail: section instead of bars, first fact instead of the fitting one, track ignored, bars dropped from the printed facts, C:/GIT/MidiGenesis-tmp/spec-handover/planted-4291-*.patch
- [X] T022 Old tests of the area stay green, the frozen 600 statements among them (FR-012) and the ones that list and show stored critiques (FR-011), tests/r6/critique/matcher/matcher_check.cpp and tests/r6/critique/check/critique_evidence_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.r6_critique_match #456, core.critique_evidence #3127, cli.r6_studio_critique #3351 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T023 Product guards with `ctest --preset agent-ninja-product`, tests/gate_scope.cmake **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: the product guards and every test of these phases, 0 failed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Dependencies & Execution Order

- T001 and T002 first; then the tests T005, T006, T009 to T014, which are red on main; then T003, T004, T007 and T008.
- T015 before T013 and T017 can be green. T018 follows T017.
- T021 to T023 need a build.

## Parallel Example

T020 touches another file than all others.

## Implementation Strategy

Stories 1, 2 and 4 are one rule in one function and come together. Story 3 needs no code of its own; its tests show that the callers use the rule.

## Phase 8: Convergence

Read against the code on 2026-12-23. "Written" means that code and test are there; **nothing was compiled and no test was run**. RF = tests/r6/critique/check/right_finding_check.cpp,
LQ = tests/cli/studio/critique/critique_check.cpp (mode local), CS = tests/r6/critique/check/critique_sources.cmake.

| Item | Code | Test | State |
|---|---|---|---|
| FR-001 bars and track kept | critique_check_guard.cpp:106-108 | RF songCases, studioCases | written |
| FR-002 place first | critique_check_match.cpp:52-76, 123 | RF plantedCases | written |
| FR-003 then the value, any that fits | critique_check_match.cpp:72 | RF songCases (two tracks), plantedCases (VERSE) | written |
| FR-004 `locator` and `number` | critique_check_match.cpp:123-134 | RF songCases, plantedCases | written |
| FR-005 section only; section and bars | critique_check_match.cpp:38-42, 57 | RF plantedCases | written |
| FR-006 track | critique_check_match.cpp:45-49, 67, 71 | RF songCases | written |
| FR-007 fact without bars | critique_check_match.cpp:55 | RF plantedCases (F5); core.r6_critique_match | written |
| FR-008 printed and given facts | critique_check_guard.cpp:128-132; critique_check_match.cpp:173-175; critique_check_tools.cpp:91 | RF toolCases, studioCases; CS | written |
| FR-009 source names the finding's bars | critique_evidence.cpp:77-90, 148-164 | RF sourceCases; CS | written |
| FR-010 command | studio_critique_check.cpp:120 | RF studioCases; CS | written |
| FR-010 MCP tool | critique_check_tools.cpp:58 | RF toolCases | written |
| FR-010 marks on a comment | independent_critic.cpp:245-246 | RF commentCases; LQ | written |
| FR-010 claims of a change | independent_critic.cpp:204; critique_check_guard.cpp:156 | RF commentCases | written |
| FR-010 error rates | critique_evidence.cpp:306 | RF plantedCases; core.critique_rates | written |
| FR-010 consistency check | critique_check_consistency.cpp:66 | RF songCases | written |
| FR-011 stored critiques | no code changes them | RF studioCases (stored report without a version) | written |
| FR-012 frozen 600 | critique_check_match.cpp:55 | core.r6_critique_match, core.critique_rates, cli.studio_critique_sources | not run |
| FR-013 public page | docs/cli/README.md:3412-3416 | read by a person | written |
| FR-014 version | critique_check_guard.h:26; independent_critic.cpp:308; docs/cli/README.md:3418 | RF commentCases, studioCases; LQ | written |
| SC-001 0 true sentences rejected | | RF songCases, studioCases | not run; the count on 24 songs is research's |
| SC-002 0 moved sentences supported | | RF songCases, studioCases | not run |
| SC-003 600 statements unchanged | | core.critique_rates | not run |
| SC-004 0 marks on a true comment | | RF commentCases; LQ | not run |
| US1 AC1, AC4 / AC2, AC3 | | RF songCases / plantedCases, sourceCases | written |
| US2 AC1 / AC2, AC3, AC4 | | RF plantedCases, songCases / songCases | written |
| US3 AC1, AC2 / AC3, AC4 | | RF commentCases, LQ / LQ, RF studioCases | written |
| US4 AC1, AC2 | | RF plantedCases | written |

- [X] T026 Build with a new configure and run the tests; tick T001 to T025 from that log only, per SC-001..SC-004 (partial), tests/cli/studio/critique/critique.cmake **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: the product guards and every test of these phases, 0 failed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T027 Confirm the two computed hashes and the new field row with the tests that write these lists, per FR-008 (partial), tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json and tests/ai/boundary/free-text-fields.tsv **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: mcp.tool_catalog_current #701, cli.r6_toolsafety_audit #3289, ai.untrusted_text_boundary #3302 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 9: User Story 2 - A place without a finding (P1, added by the lead)

**Goal**: only a value that belongs to a finding elsewhere is called a wrong place; any other value at a place without a finding is unsupported (FR-015).

**Independent Test**: one right value for a bar without a finding, and one value moved from another bar.

- [X] T028 [US2] Test: a right value for a bar without a finding is `unsupported`, `no_finding_at_place`; a value moved from another bar is `contradicted`, `locator`; without a value the label stays; "in the chorus" for CHORUS_1 is unsupported, tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T029 [US2] Test: the command, the MCP tool and the mark on a comment show the reason, tests/r6/critique/check/right_finding_check.cpp and tests/r6/critique/check/critique_sources.cmake **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.studio_critique_sources #3039 and mcp.critique_sources #3129 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T030 [US2] The rule in the matcher, src/orchestration/critique_check_match.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T031 [US2] The source of such a sentence names no fact and says why, src/orchestration/critique_evidence.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T032 [US2] The rule on the public page, docs/cli/README.md **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/cli/README.md:3794-3808
- [X] T033 (2026-12-24, 4291-plants-run-2026-12-24/: no-finding-contradicted B09, unknown-section B19, moved-unsupported B08 red) [US2] Planted faults: always contradicted, a missing section not told apart, a moved value called unsupported, C:/GIT/MidiGenesis-tmp/spec-handover/planted-4291-no-finding-contradicted.patch, planted-4291-unknown-section.patch and planted-4291-moved-unsupported.patch
- [X] T034 [US2] The 50 wrong-bar statements of the frozen set stay contradicted in the changed program, tests/r6/critique/matcher/matcher_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.r6_critique_match #456, core.critique_evidence #3127, cli.r6_studio_critique #3351 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 10: Convergence

Read again after FR-015, on 2026-12-23. These rows replace those of phase 8 with the same item; the other rows stay valid, but their line numbers in critique_check_match.cpp after line 77 and
in critique_evidence.cpp after line 79 moved. **Nothing was compiled and no test was run.**

| Item | Code | Test | State |
|---|---|---|---|
| FR-004 `number`; `locator` for a value found elsewhere or no value | critique_check_match.cpp:86-90, 138-152 | RF songCases, plantedCases; core.r6_critique_match | written |
| FR-015 `no_finding_at_place` | critique_check_match.cpp:79-83, 143 | RF songCases, plantedCases | written |
| FR-015 the command shows the reason | studio_critique_check.cpp:120 | RF studioCases; CS | written |
| FR-015 the MCP tool shows the reason | critique_check_tools.cpp:58 | RF toolCases | written |
| FR-009 source of such a sentence | critique_evidence.cpp:80 | RF sourceCases | written |
| FR-013 public page | docs/cli/README.md:3412-3418 | read by a person | written |
| US2 AC5 | | RF songCases | written |
| SC-003 the 50 wrong-bar statements | | core.r6_critique_match, core.critique_rates | by calculation all 50 stay; not run in the changed program |

- [X] T035 Build once and run the tests of phases 1 to 9 together; tick from that log only, per FR-015 and SC-003 (partial), tests/cli/studio/critique/critique.cmake **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: the product guards and every test of these phases, 0 failed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 11: After the independent reading (2026-12-23)

**Goal**: FR-014 for every answer with labels, FR-016. The tests come first, in one commit without the code.

- [X] T036 [US3] Test: the command, the MCP tool, the error rates and the consistency check name version 2; a report whose comment could not be checked names none, tests/r6/critique/check/right_finding_check.cpp, tests/r6/critique/check/critique_sources.cmake, tests/r6/critique/check/golden-check.json and tests/r6/critique/consistency/r6_critique_consistency.cmake **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, cli.r6_critique_check #3038, cli.studio_critique_sources #3039, cli.r6_critique_consistency #3041 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T037 [US4] Test: a sentence with a track and no place is not checkable, with the value of the whole song, with that of a finding and with any other value; above the median too; its source says why; with bars or a section nothing changes; without the word "track" the whole song counts, tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T038 [US3] The version in every answer with labels and in its description (FR-014), src/orchestration/critique_check_guard.cpp, src/orchestration/critique_evidence.cpp, src/orchestration/independent_critic.cpp, src/cli/studio/studio_critique_check.cpp, src/cli/studio/studio_critique_consistency.cpp and src/mcp/tools/critique_check_tools.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358, cli.r6_critique_check #3038, cli.studio_critique_sources #3039, cli.r6_critique_consistency #3041 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T039 [US4] The rule in the matcher and the sentence of the source (FR-016), src/orchestration/critique_check_match.cpp and src/orchestration/critique_evidence.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 passed (plantedCases, sourceCases, trackWithoutPlaceCases; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T040 The line of the tool in tests/fixtures/mcp/interop/tools.catalog.txt follows the output description **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: mcp.tool_catalog_current #701, cli.r6_toolsafety_audit #3289, ai.untrusted_text_boundary #3302 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T041 Both rules on the public page, docs/cli/README.md **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/cli/README.md:3794-3808
- [X] T042 (2026-12-24, all ten applied to 5ae0ef074e and were red: B05, B12, B06, B18, B17, B10, B11, B14, B15, B03 in 4291-plants-run-2026-12-24/) Planted faults as patches in C:/GIT/MidiGenesis-tmp/spec-handover, each with the test that must fail; every patch must apply to the branch: planted-4291-check-no-version.patch, planted-4291-rates-no-version.patch, planted-4291-consistency-no-version.patch, planted-4291-unchecked-version.patch and planted-4291-track-whole-song.patch; from before and in no task yet: planted-4291-no-version.patch, planted-4291-one-bar-late.patch, planted-4291-section-touch.patch, planted-4291-source-of-section.patch and planted-4291-bars-inside.patch
- [X] T043 (2026-12-24, group-logs/g4/test-all-1.log green at 5ae0ef074e; every 4291 plant red, 4291-plants-run-2026-12-24/) Run T035 with these tests, and every planted fault (log)

T036 and T037 come before T038 and T039. T040 follows T038. T042 and T043 need all code.

## Phase 12: After the second independent reading (2026-12-23)

**Goal**: a true sentence is supported in every usual spelling of its bars (FR-017), and the generated command list names the new member.

**Independent Test**: one finding over two bars and one over four, each said in every spelling, with the right and with wrong bars.

- [X] T044 [US1] Test: "3-4" with a hyphen, a long dash, a minus sign and a hyphen that does not break the line, with and without spaces, "to", "through" and "and": supported by the right finding, also with the bars at the start of the sentence; with wrong bars `locator`, with a wrong value `number`; "in bar 2 - 0.30" keeps bar 2 and the value; two sentences joined by "and" stay two; "bars 2 and 7" stays as before; the song's own findings, a model's comment and the command with a long dash, tests/r6/critique/check/right_finding_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 (rangeSpellingCases) and core.r6_critique_splitter #454 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T045 [US1] One function reads the bars for the value, the place and the cut between two sentences (FR-017), src/orchestration/critique_check.cpp **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.critique_right_finding #3358 (rangeSpellingCases) and core.r6_critique_splitter #454 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T046 [US1] The spellings on the public page, docs/cli/README.md **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/cli/README.md:3794-3808
- [X] T047 (2026-12-24: long-dash B07b (the patch was corrected to compile: its unused helper failed /WX), bars-and B02b, value-as-bar B20, each red in core.critique_right_finding) [US1] Planted faults: the long dash is not read, "and" is not read, a value after a dash is read as a bar, C:/GIT/MidiGenesis-tmp/spec-handover/planted-4291-long-dash.patch, planted-4291-bars-and.patch and planted-4291-value-as-bar.patch
- [X] T048 Renew the generated command list for the member `checker_version` of `critique check`, `critique rates` and `critique consistency`, with the programs of the first build: `mg_core_tests r6_studio_catalog_check docs <file> --write`; then run governance.r6_studio_catalog_docs and the test of the interface index, tests/resources/generated/reference/cli/command-catalog.md and tests/resources/generated/reference/interfaces/interface-index.json **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: governance.r6_studio_catalog_docs #3269 and governance.interface_index #724 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T049 (2026-12-24, test-all-1.log: core.r6_critique_splitter and core.r6_critique_splitter_real_recall passed with the T043 tests) Run T043 with these tests; the splitter's own tests and the 600 frozen statements are part of it (log), tests/r6/critique/splitter/splitter_check.cpp and tests/r6/critique/splitter/real_recall_check.cpp

T044 comes before T045. T047 follows T045. T048 and T049 need a build.

## Phase 13: Convergence

Read again after FR-017, on 2026-12-23. These rows are new or replace the rows with the same item. **Nothing was compiled and no test was run**; what remains is T048 and T049, so no task is added.
RF = tests/r6/critique/check/right_finding_check.cpp.

| Item | Code | Test | State |
|---|---|---|---|
| FR-017 the spellings: the place | critique_check.cpp:151-187, 249 | RF rangeSpellingCases, songCases | written |
| FR-017 the second number is not the value | critique_check.cpp:192 | RF rangeSpellingCases ("In bars ...", with the right and a wrong value) | written |
| FR-017 "and" does not cut the sentence | critique_check.cpp:444-449 | RF rangeSpellingCases, " and " and the two joined sentences | written |
| FR-002, FR-004 wrong bars are still marked | critique_check_match.cpp, unchanged | RF rangeSpellingCases, wrong bars in every spelling | written |
| FR-012, SC-003 the 600 statements | critique_check.cpp:170 | core.r6_critique_splitter, core.r6_critique_match, core.critique_rates | by calculation all bars are read as before; not run |
| FR-013 public page | docs/cli/README.md:3413-3414 | read by a person | written |
| SC-004, US1 AC5 a comment and the command with a long dash | | RF commentCases, studioCases | written |
| Known limits: single bars; the deviation; the track before the word | none | RF rangeSpellingCases ("bars 2 and 7") for the first | stated in the spec |
| FR-014 in the generated command list | tests/resources/generated/reference/cli/command-catalog.md | governance.r6_studio_catalog_docs | open, T048 |

## Phase 14: Convergence

- [X] T050 (2026-12-24, test-all-1.log: docs.plan_and_critique_texts passed; 9e1a1fe735) Add a registered docs place check that docs/cli/README.md, "Evidence behind a critique", says how the place of a sentence is compared (bars, section, track, the spellings of a range) per FR-013 (partial)
