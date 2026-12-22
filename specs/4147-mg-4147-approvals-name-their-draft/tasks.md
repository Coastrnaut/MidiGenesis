# Tasks: MG-4147 Approvals name the draft they came from, and the version shows it

**Input**: spec.md, plan.md, data-model.md, contracts/revision-draft.md · **Tests**: requested (each AC on the person's way,
with a planted fault). One test file: `tests/gui/test_mg4147_approval_draft.cpp` (runner `mg_studio_tests`, offscreen,
offline). Run folder for planted-fault logs: `C:/GIT/MidiGenesis-tmp/slot-4/mg4147/`.

## Phase 1: Setup

- [ ] T001 Register the test in tests/qt/CMakeLists.txt: link `test_mg4147_approval_draft` with `mg_studio_cli`, timeout 300; backlog names `backlog.mg_4147.ac01` (approveNamesDraft partialNamesDraftEdited), `.ac02` (commandsShowDraft), `.ac03` (reopenShowsSame), offscreen environment, RESOURCE_LOCK qt-offscreen

## Phase 2: User Story 1 - An approval remembers its draft (P1)

**Independent test**: slots `approveNamesDraft`, `partialNamesDraftEdited` (AC-1). Fixture: an attached StudioDocument in a
temporary folder, a seed song by the person, drafts stored by `orch::storeIngestedCandidate` with provenance role
`bass_specialist`, model `qwen-label`.

- [ ] T002 [US1] Write slot `approveNamesDraft` (the document's Approve of a stored draft, the call the composer session's Approve makes: head metadata `draftSource` = the draft revision and hash, `editedBeforeApproval` false) and slot `partialNamesDraftEdited` (the candidate decisions panel's Accept part on a draft that adds notes in bars 3 and 5, bars 3-3 chosen: `draftSource` names the draft, `editedBeforeApproval` true) in tests/gui/test_mg4147_approval_draft.cpp
- [ ] T003 [US1] Add `draftSource` (default none) to `DocumentBridge::commitEnvelope` and set `req.draftSource = candidate` in `acceptPartial` (include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp); pass the draft revision from `acceptStoredCandidate` (src/workspace/workbench_bridge.cpp)

## Phase 3: User Story 2 - The version shows its draft (P1)

**Independent test**: slot `commandsShowDraft` (AC-2).

- [ ] T004 [US2] Write slot `commandsShowDraft` in tests/gui/test_mg4147_approval_draft.cpp: `studio revision show` of both approvals prints `draft` {revision, hash}, `draft_role` "bass_specialist", `draft_model` "qwen-label", `edited` false / true; `studio history list` rows of the two approvals carry the same four fields and the seed's row none
- [ ] T005 [US2] Add the draft fields to `studio revision show` and `studio history list` and their output schemas in src/cli/studio/studio_branch.cpp ("`draft_role` left out when the draft's record cannot be read or names none; `draft_model` left out when none")

## Phase 4: User Story 3 - Still so after reopening (P2)

**Independent test**: slot `reopenShowsSame` (AC-3).

- [ ] T006 [US3] Write slot `reopenShowsSame` in tests/gui/test_mg4147_approval_draft.cpp: capture both commands' output, destroy the document, attach a new one to the same folder (raw transcripts not kept), the output is byte-identical

## Phase 5: Polish

- [ ] T007 Build `mg_studio_tests` only; run the new slots and the targeted areas (`test_candidate_decisions_panel`, selective acceptance, workbench and branch CLI tests)
- [ ] T008 Planted faults (one build): (a) no draft on Approve → ac01 approve, ac02, ac03 fail; (b) no draft on partial → ac01 partial fails; (c) fields not printed → ac02 fails; restore, rebuild, all pass; logs in the run folder
- [ ] T009 Record the FR/SC/AC table with file:line and test names in specs/4147-mg-4147-approvals-name-their-draft/tasks.md (converge)

## Dependencies

T001 first; US1 before US2 (the commands show what US1 stores) and US3. All test tasks share one file (sequential).

## Strategy

MVP is US1. Tests first, then code, one build, then one planted-fault build.
