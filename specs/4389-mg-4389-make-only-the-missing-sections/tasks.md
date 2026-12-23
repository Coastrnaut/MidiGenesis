# Tasks: Make only the missing sections of a stopped song (MG-4389)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/command.md, contracts/approval.md, quickstart.md in this folder

**Prerequisites**: plan.md, spec.md

**Tests**: requested; written first and red for the right reason on today's code. `composeWithoutStopIsUnchanged` is green on today's code and red with its planted fault.

**Organization**: by user story. A box is ticked only from a build and a log.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Look whether the checks of a song folder and of an archive accept a blob that only an event names (pattern: src/orchestration/batch_campaign.cpp:548); if not, their list of known events gets the two new ones
- [ ] T002 tests/core_standalone/compose_continue_check.cpp (new, registered beside time_stop_check): the counting clock of tests/core_standalone/time_stop_check.cpp, a song folder on disk, the form `A:16,B:16,C:16,D:16`, the section hash of data-model.md

## Phase 2: Foundational - the stop keeps its record

- [ ] T003 tests/core_standalone/compose_continue_check.cpp: `stopKeepsRequestAndList`, `unsavedListIsSaid`, `composeWithoutStopIsUnchanged` (FR-001, FR-012)
- [ ] T004 include/midigenesis/orchestration/compose_stop.h, src/orchestration/compose_stop.cpp: the record of data-model.md, written and read; the check of the fingerprint with the request read back
- [ ] T005 src/orchestration/full_song_workflow.cpp: the record is written after a time stop, and only then

## Phase 3: User Story 1 - Finish the song from where it stopped (P1)

**Goal**: one command adds the missing parts.

**Independent Test**: a folder with a stopped song, then the real command.

- [ ] T006 [US1] tests/core_standalone/compose_continue_check.cpp: `twoOfFourSectionsAreCompleted`, `stopBeforeAnySectionKeepsAllParts`, `continuedEqualsUninterrupted` (a stop in each stage), `stoppedDraftAndMainStay`, `secondStopIsContinuedToo`, `secondContinueNamesTheFirstResult`, `clashedPartStaysMissing` (FR-002 to FR-005, FR-009, FR-010, FR-013)
- [ ] T007 [US1] tests/scripts/compose_cli_check.cpp: `stopPrintsTheNextCommand`, `answerNamesTheAddedParts`, `noReviewUnlessAsked`, `reviewLeavesTheContinuedDraft` (FR-001, FR-008, FR-010)
- [ ] T008 [US1] include/midigenesis/orchestration/full_song_workflow.h, src/orchestration/full_song_workflow.cpp: start from a draft with a list of parts; the stages take only these; parts written before count as written; no plan draft is made; `compose.continued` is stored
- [ ] T009 [US1] src/cli_ws/ws_cli.cpp: `--continue`, the line at the stop, the answer and the usage text by contracts/command.md

## Phase 4: User Story 2 - Never another song in the same draft (P1)

**Goal**: another request or program is refused.

**Independent Test**: one option changed at a time.

- [ ] T010 [US2] tests/scripts/compose_cli_check.cpp: `otherSeedIsRefused` (and one row for each further song option), `changedBriefIsRefused`, `sameOptionsAreAccepted`; no new draft after a refusal (FR-006)
- [ ] T011 [US2] tests/core_standalone/compose_continue_check.cpp: `otherProgramVersionIsRefused` (FR-006)
- [ ] T012 [US2] src/orchestration/compose_stop.cpp, src/cli_ws/ws_cli.cpp: given options laid over the stored request, compared field by field; the fingerprint compared before anything is written; the refusals `branch`, `no_record`, `request`, `program`

## Phase 5: User Story 3 - My edits stay (P2)

**Goal**: the present draft counts.

**Independent Test**: three edited drafts.

- [ ] T013 [US3] tests/core_standalone/compose_continue_check.cpp: `editInAFinishedSectionStays`, `ownNotesInAMissingPartStay`, `removedSectionIsRefused` (FR-003, FR-007)
- [ ] T014 [US3] src/orchestration/compose_stop.cpp, src/orchestration/full_song_workflow.cpp: the comparison of the form, the look at each missing part, the locks as in a compose

## Phase 6: User Story 4 - A song made with an AI is not continued behind my back (P2)

**Goal**: refused, 0 requests.

**Independent Test**: scripted stand-in.

- [ ] T015 [US4] tests/core_standalone/full_song_check.cpp, with full_song_mocks.h: `draftMadeWithAnAiIsRefused` (FR-011)
- [ ] T016 [US4] src/orchestration/full_song_workflow.cpp: `made_by` in the record; `compose.continue.ai` before any provider is made

## Phase 7: Polish

- [ ] T017 [P] docs/cli/README.md: the places named in contracts/command.md
- [ ] T018 [P] specs/1631-mg-1631-song-workspace-musician-persist-part-1-of-2-part-2/amendments/001.md: the stop now keeps a record and prints one more line
- [ ] T019 Planted faults of the table in spec.md, one build each, each turns exactly its test red; written down in the commit message of the tests
- [ ] T020 Run quickstart.md, steps 1 to 5

## Dependencies

Phase 2 comes first, then story 1. Stories 2, 3 and 4 build on story 1 and are independent of each other, but story 2 must be in before the command is given to anybody. The first useful part is phase 2 with stories 1 and 2.
