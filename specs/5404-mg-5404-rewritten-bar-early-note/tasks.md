# Tasks: Writing a bar again keeps the early first note of the next bar

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/owned-bars.md, quickstart.md

**Tests**: first, each with a planted fault that must turn it red. No planted fault is run before the owner's yes.

**Boxes**: ticked only from a reviewer's written report or a test log.

## Phase 1: Setup

- [ ] T001 Register the program `owned_bars_check` with the cases `rule`, `fit`, `patch`, `region`, `check`, `selection`, `ways`, `locks`, `stored`, `verb`, `evolve`, `proposal`, `candidate`, `campaign`, `campaign_new` as `core.owned_bars.<case>` in `tests/workspace/CMakeLists.txt`, and `cli.patch_keeps_next_bar` in `tests/cli/CMakeLists.txt`

## Phase 2: The shared question (blocks every story)

- [ ] T002 Case `rule` in `tests/core_standalone/owned_bars_check.cpp`: the table of `contracts/owned-bars.md`; the last bar; an edge between lines; a change of metre (FR-001, FR-004) [planted: every note before a line counts as next bar]
- [ ] T003 Case `fit` in the same file: a new note ends where the kept early note starts; a new early note starts on the line beside a kept note; other pitches and kept notes stay (FR-005) [planted: the new note left out]
- [ ] T004 Add `include/midigenesis/core/owned_bars.h` on `startsEarlyFor` of MG-5403 (FR-002)

## Phase 3: User Story 1 - The bar next door keeps its first note (P1)

**Independent test**: `core.owned_bars.patch`, `cli.patch_keeps_next_bar`

- [ ] T005 [US1] Case `patch`: the small plan of `tests/fixtures/mgl/transaction` with an early first note put into bar 2 of the bass: `regenerate_phrase` of bar 1 keeps it, of bar 2 removes it; each of the four bars is written once and no note of another bar changes; a new motif in section A keeps the early first note of section B (AC-1, SC-002) [planted: today's comparison by ticks]
- [ ] T006 [P] [US1] User path in `tests/cli/patch_keeps_next_bar.cmake`: compile, patch bar 1, read bar 2 with the real program; the same with `"early_notes": 0` (AC-1, AC-5)
- [ ] T007 [US1] Rule 1 in `replaceRegion`, `regeneratePhrase` and `replaceMotif` in `src/mgl/transaction.cpp`

## Phase 4: User Story 2 - Every way in gives the same answer (P1)

**Independent test**: `core.owned_bars.region`, `.check`, `.ways`

- [ ] T008 [US2] Case `region`: `regenerateRegion` of bar 1 keeps the note, of bar 2 removes it (AC-2)
- [ ] T009 [US2] Case `check`: `checkScopedResult` refuses a result that loses the early note of the next bar (`regen.outside_scope`) and accepts a new first note 2 ticks early; refuses 21 ticks (AC-2) [planted: the check on the old rule]
- [ ] T010 [US2] Case `ways`: a developed motif, pipeline output, a take, a paste (replace and insert), a proposal placed on a newer version, a model's phrase (scripted): each on bar 1, bar 2 stays (AC-2) [planted: one way in left on the old rule]
- [ ] T011 [US2] Region edits and their check in `src/generators/edit.cpp`
- [ ] T012 [US2] `src/generators/motif_develop.cpp`, `src/generators/pipeline.cpp`, `src/workspace/take_comp.cpp`, `src/pianoroll/clipboard.cpp`, `src/workspace/stale_proposal.cpp`, `src/ai/ai.cpp`
- [ ] T013 [US2] Verb answers in `src/ai/verb_reply.cpp` and `wholeScoreEventDiff` in `src/ai/verbs.cpp`; controllers and bends keep the tick. Case `verb` counts the early note of bar 2 that an answer for bar 1 takes away; a case in `tests/core/test_ai_verbs.cpp` answers for the bass of bars 13-16 and keeps the early first note of bar 17, and an answer that changes it is refused

## Phase 5: User Story 3 - Only early first notes are treated this way (P2)

**Independent test**: `core.owned_bars.selection`, `core.owned_bars.rule`

- [ ] T014 [US3] Case `selection`: a selection that ends between lines goes by the start tick at that edge; one that ends on a line keeps the early note (AC-3) [planted: the rule at every edge]
- [ ] T015 [US3] `src/generators/scoped_write.cpp`

## Phase 6: User Story 4 - Locks win (P1)

**Independent test**: `core.owned_bars.locks`

- [ ] T016 [US4] Case `locks`: bar 1 locked, bar 2 written: the early note stays and `crossingKept` names it; a locked early note stays; by patch the same, and a new early note starts on the line (AC-4, FR-006) [planted: the early note of a locked bar 1 removed when bar 2 is written]
- [ ] T017 [US4] `crossingKept` in `src/generators/edit.cpp` leaves out what is removed; locks before the first line in `replaceRegion`

## Phase 7: User Story 5 - Stored songs and stored changes stay as they are (P1)

**Independent test**: `core.owned_bars.stored`

- [ ] T018 [US5] Case `stored`: a patch text without the field read as a stored change gives the old result and the same bytes when written; as a request the new result; 1 and 0 are kept; 2 is refused with `mgl.tx.schema.type` (AC-5, FR-007, FR-008) [planted: new rule used for an old record]
- [ ] T019 [US5] Field `early_notes` ("0 = start tick, 1 = early-note rule; another value is refused") and `loadRecordedTransactionJson` in `include/midigenesis/mgl/transaction.h` and `src/mgl/transaction.cpp`; used in `src/orchestration/durable_critique.cpp` and `src/orchestration/critique_loop_review.cpp`
- [ ] T020 [US5] Case in `tests/core_standalone/durable_critique_check.cpp`: a loop stopped after a round of the old rule goes on; the old round leads to its version, the next one names rule 1 (US5 scenario 3) [planted: the request reader used for the replay]

## Phase 8: The evolution (second step, own rule number)

- [ ] T021 [US2] Tests first: a mutation, a crossover and a refinement of bar 1 keep the early note of bar 2; a stored campaign without the number goes on with the old rule and gives the same final hash (FR-003, FR-011) in the cases `evolve` and `campaign` of `tests/core_standalone/owned_bars_check.cpp` and in `r7_campaign_identity_check.cpp`, whose ten values from before must hold [planted: new rule for an old campaign]
- [ ] T022 [US2] The rule number in the settings of a run; `src/evolution/evolution.cpp`, `mutation_catalog.cpp`, `crossover_catalog.cpp`, `local_refinement.cpp`, `campaign.cpp`, `staged_campaign.cpp`, `lab_commands.cpp`

## Phase 8a: Waiting proposals and unread campaigns (after the review of 2026-12-31)

- [ ] T027 [US2] [US5] Tests first: cases `proposal` and `candidate` of `tests/core_standalone/owned_bars_check.cpp` (US2 scenario 4, US5 scenario 4, FR-013) [planted: today's rule used for a proposal that names none]
- [ ] T028 [US2] [US5] The number in `ScopedProposal`, `CandidateRecord`, `ProposalContext` and `DeclaredScope`; `edit.cpp`, `candidate_record.cpp`, `candidate_flow.cpp`, `stale_proposal.cpp`, `stale_edit.cpp`, `scope_check.cpp`, `scoped_accept.cpp`, `verb_reply.cpp`
- [ ] T029 [US5] Tests first: an unread `campaign.json` in case `campaign`, plain and staged (US5 scenario 7, FR-014) [planted: the run goes on with rule 1]; case `campaign_new`: 16 new jobs give the songs of rule 1 and at least one differs from rule 0 (US5 scenario 6, FR-011) [planted: rule 1 stored and rule 0 used]
- [ ] T030 [US5] The refusal in `src/evolution/campaign.cpp` and `src/evolution/staged_campaign.cpp`
- [ ] T031 [US5] A folder whose `campaign.json` is gone goes on from its checkpoint by its own rule, plain and staged, test first in case `campaign`; the refusal of T029 compares every file of the folder (FR-014) [planted: a campaign without the file always gets rule 1]

## Phase 8b: The checks behind the program's own repairs and a role's task (after the reading of 2026-12-31)

**Independent test**: `core.owned_bars_repair.*`, `core.contextual_actions`, `core.parallel_roles_standalone`, `test_result_ingestion`

- [ ] T032 [US2] Tests first: `tests/core_standalone/owned_bars_repair_check.cpp` with the cases `revision`, `transition`, `form`, `return`, `loop`, `arms`, `side`, `bass`, `voices` (counterpoint), `drums`, `strings` (orchestrator) and `variant`; case `early` of `critique_exception_check.cpp` as `core.owned_bars_repair.exception`. Each: a repair of bars that begin with an early first note is not thrown away; where the check can be asked directly, a change of the next bar's early first note is refused (FR-015)
- [ ] T033 [US2] The specialists `revision`, `transition`, `form`, `bass`, `counterpoint`, `percussion` and the orchestrator; `autonomy_loop.cpp`, `revision_arms.cpp`, `critique_iteration.cpp`, `durable_critique.cpp` in `src/orchestration` (FR-015)
- [ ] T034 [US2] Tests first: "early first note" in `contextual_actions_check.cpp` (Regenerate is kept, a correction of the bar before works), `toolRunTakesAnEarlyFirstNote` in `tests/unit/test_result_ingestion.cpp`, two tasks on one early note in `parallel_roles_check.cpp` (FR-015, FR-016)
- [ ] T035 [US2] `IngestScope::ownedBars` and the six scopes; the footprint of a tool run; the conflict of two tasks in `parallel_roles.cpp`; `inline_correction.cpp` (FR-015, FR-016)

## Phase 9: Golden values and end

- [ ] T023 First run: compare each changed value with research.md R6; anything else is a fault (FR-012, SC-005). New values in `tests/core_standalone/engine_that_played_check.cpp`, with the reason
- [ ] T024 Read the diff: no request text, no tool of a role and no reader of songs changed (FR-009, FR-010); the prompt hash tests stay green; the tool catalogue and the census change in the four lines each that research.md R6 names
- [ ] T025 Targeted tests: quickstart.md, the region, motif, take, clipboard, verb, critique and patch tests, the CLI, MCP and studio suites
- [ ] T026 The owner's yes to the changed results and to running the planted faults; join together with MG-5403

## Dependencies

MG-5403 → T001 → T002..T004 → all stories. T007 and T019 change one file and are written together. Phase 8 comes after a green build of phases 1 to 7.
T023 needs a build. T026 is last.

## Parallel work

T006 has a file of its own. The cases share one file, so one person writes them. T012, T013 and T015 are separate files.

## Strategy

US1 with US5 is the smallest step that can be used. US2 follows at once, because a check on the old rule would refuse correct results.
