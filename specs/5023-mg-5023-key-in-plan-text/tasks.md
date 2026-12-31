# Tasks: An access key in the plan text is stored nowhere

**Input**: Design documents from `specs/5023-mg-5023-key-in-plan-text/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: asked for. Every key is made up. Each test names the planted fault that must turn it red.

## Phase 1: Setup

No task.

## Phase 2: Foundational

- [ ] T001 `jsonTextWithoutKeys` in include/midigenesis/core/key_text.h, moved from src/composer/quickstart.cpp; the tests of MG-4498 in tests/core_standalone/composer_quickstart_check.cpp stay green

## Phase 3: User Story 1 - My key doesn't land in the song with the plan text (P1)

**Goal**: no draft, version or run holds a typed key. **Independent test**: workspace_checkpoint_check and test_mg4942_brief_follows_branch.

- [ ] T002 [P] [US1] Test checkKeysStayOut (first half) in tests/core_standalone/workspace_checkpoint_check.cpp: the three drafts refuse a key through both doors, the last text stays, "SK-Bratislava" is stored, another draft isn't asked [planted: the
  check left out in `CheckpointScheduler::setDraft`; in `ws::saveDraft`] (FR-001, SC-004)
- [ ] T003 [P] [US1] Tests in tests/core_standalone/workspace_plan_bridge_check.cpp and tests/core_standalone/mcp_authoring_check.cpp: no version and no candidate from a text with a key [planted: the check left out in `compilePlan`; in `compileCandidate`] (FR-003)
- [ ] T004 [US1] Tests aKeyInThePlanTextIsNotAppliedWithoutASong, aKeyInThePlanTextStaysInTheWindow and aKeyTypedBeforeOpeningStaysInTheWindow in tests/gui/test_mg4942_brief_follows_branch.cpp: typing, Save draft, Apply, the checkpoint, the branch switch, and the text without the key again [planted: the
  check left out in `CheckpointScheduler::setDraft`; in `applyPlan`] (FR-001 to FR-003, SC-001)
- [ ] T005 [US1] Test aPlanWithAKeyStaysInTheEditor in tests/gui/test_mg4767_edit_here.cpp [planted: `planOnlyHere` not used, so the song's text replaces the typed one] (FR-002)
- [ ] T006 [US1] The refused start in tests/gui/test_composer_resume_run.cpp [planted: the check left out in `startFromPlanText`] (FR-004)
- [ ] T018 [P] [US1] Tests in tests/core_standalone/composer_quickstart_check.cpp and workspace_plan_bridge_check.cpp: each invisible character inside a key, a plain key behind a written-out escape, a run of 900,000 characters
  [planted: `invisibleBytes` finds nothing; the plan text read as it stands only] (FR-003, FR-008)
- [ ] T019 [P] [US1] Tests in tests/core_standalone/workspace_legacy_import_check.cpp and tests/cli/studio/album_planned/album_planned_check.cpp: no version from a plan file with a key, in a remark or a title [planted: the check left out in
  `importLegacy`; in `album add-track`] (FR-003, SC-005)
- [ ] T023 [P] [US1] Tests in tests/r6/autonomy/cli/auto_cli.cmake (`auto run`, from a plan and from a mock answer) and tests/cli/studio/reports/album_record_check.cpp (`auto album`): a key in a title, nothing is written [planted: the
  check left out in `cmdAutoRun`; in `checkPlanText`] (FR-003, SC-005)
- [ ] T020 [P] [US1] Test in tests/core_standalone/workspace_service_check.cpp: `checkpoint.create` refuses a draft with a key [planted: the check left out there] (FR-009)
- [ ] T007 [US1] `draftHoldsNoKey`, `saveDraft` and `compilePlan` in src/workspace/plan_bridge.cpp, `setDraft` in src/workspace/checkpoint_scheduler.cpp, `compileCandidate` in src/mcp/tools/authoring_tools.cpp
- [ ] T008 [US1] `offerDraft` and `applyPlan` in src/gui/mgl_editor.cpp, `editHere` in src/gui/mainwindow.cpp, `startFromPlanText` in src/gui/composer_session.cpp

## Phase 4: User Story 2 - An old key leaves the song, my text stays (P1)

**Goal**: the next checkpoint of an old song has no key and all the rest. **Independent test**: workspace_checkpoint_check.

- [ ] T009 [P] [US2] Test checkKeysStayOut (second half) in tests/core_standalone/workspace_checkpoint_check.cpp: a bundle of an earlier version; the exact cleaned texts, the other draft unchanged, one checkpoint is enough [planted: `keysRemoved` not set, so
  the old bundle stays; the draft erased instead of cleaned] (FR-007, SC-003)
- [ ] T010 [US2] Tests anOldPlanTextAndBriefLoseOnlyTheKey and anUnreadableBriefWithAKeyIsCopiedWithoutIt in tests/gui/test_mg4942_brief_follows_branch.cpp [planted: the cleaning left out in `readDrafts`] (FR-007)
- [ ] T021 [P] [US2] Tests in tests/core_standalone/checkpoint_residual_check.cpp (resume) and session_controls_check.cpp (save and close): an old draft with a key is carried on without it [planted: `WorkspaceService::checkpoint` stores
  what it gets] (FR-009, SC-003)
- [ ] T022 [US2] `checkpointDraftWithoutKeys` in src/workspace/plan_bridge.cpp, used in src/workspace/service.cpp
- [ ] T011 [US2] `readDrafts` in src/workspace/plan_bridge.cpp, `CheckpointScheduler::create` in src/workspace/checkpoint_scheduler.cpp

## Phase 5: User Story 3 - My key doesn't land in a plan of the Plan editor (P2)

**Goal**: no plan with a key is stored. **Independent test**: plan_editing_check.

- [ ] T012 [P] [US3] Tests in tests/core_standalone/plan_editing_check.cpp: each of the 10 text fields, an alternative's name, a plan of an earlier version shown, not started and saved again [planted: `keyRules` left out in `textRules`; in `start`; one
  field left out] (FR-005, SC-002)
- [ ] T013 [P] [US3] Test in tests/core_standalone/refused_plan_check.cpp: a repaired text with a key [planted: the check left out in `repairRefused`] (FR-006)
- [ ] T014 [US3] `keyRules` in src/orchestration/plan_editing.cpp, `repairRefused` in src/orchestration/llm_song_plan.cpp

## Phase 6: Polish

- [ ] T015 Run the areas workspace, plan editing, MCP and studio windows; name the log
- [ ] T016 Show each plant red and the code green; name the log
- [ ] T017 The owner has read the sentence about an old key that was taken out (FR-008)

## Dependencies

T001 first. T007 before T008. T011 after T007. T014 alone. T015 to T017 last. Joins together with MG-4498 and MG-4942.

## Parallel Example

T002, T003, T009, T012 and T013 are in files of their own.

## Implementation Strategy

Story 1 and 2 are one delivery: refusing new keys alone would leave the old one in each checkpoint. Story 3 can stand alone.
