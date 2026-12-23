# Tasks: MG-4146 An AI edit applied in the studio is recorded as the model's work

**Input**: spec.md, plan.md, data-model.md, contracts/authorship.md · **Tests**: requested (each AC on the person's way,
with a planted fault). One test file: `tests/gui/test_mg4146_ai_authorship.cpp` (runner `mg_studio_tests`, offscreen,
mock backends only). Run folder for planted-fault logs: `C:/GIT/MidiGenesis-tmp/slot-4/mg4146/`.

## Phase 1: Setup

- [X] T001 Register the test in tests/qt/CMakeLists.txt: link `test_mg4146_ai_authorship` with `mg_mcp` and `mg_studio_cli`, timeout 300, and add the backlog names `backlog.mg_4146.ac01` (panelApplyNamesModel listApplyNamesModel), `.ac02` (createNamesModel chartRepairAndMcpPatchNameUnknownModel), `.ac03` (exportCarriesMark), `.ac04` (variantStaysUnmarked), `.ac05` (oldApprovalsRead) with the offscreen environment and RESOURCE_LOCK qt-offscreen

## Phase 2: Foundational (workspace and orchestration seams)

- [X] T002 Add `kUnknownModel` ("unknown-model"), `modelLabel(raw)` ("printable ASCII without space, `@` or backslash (others become `-`), at most 128 bytes; a key-like or empty label becomes `unknown-model`"), `ApprovalAuthor` and `ApprovalAuthorLookup` to include/midigenesis/workspace/ai_provenance.h and src/workspace/ai_provenance.cpp; `aiProvenanceMark(service, snap, lookup = {})` counts a Model answer and lists `unknown-model` as "unknown model"
- [X] T003 Add `candidateModel(const FlowCandidate&)` and `approvalAuthorLookup(ws::WorkspaceService&)` to include/midigenesis/orchestration/candidate_flow.h and src/orchestration/candidates/candidate_flow.cpp (lazy, one flow per branch; reason parsed for `[candidate <id>]`; unreadable → Unknown)

## Phase 3: User Story 1 - An applied AI edit says the model wrote it (P1)

**Independent test**: slots `panelApplyNamesModel`, `listApplyNamesModel` (AC-1).

- [X] T004 [US1] Write slots `panelApplyNamesModel` (AI panel section edit with the scripted mock "Mock Claude Code" on an attached StudioDocument: approval by the person with provider `candidate.ai_verb` / `Mock-Claude-Code`; the roll view marks the added notes Model and keeps the others' author) and `listApplyNamesModel` (candidate list Apply of a kept ai_verb candidate naming a provider; a second candidate whose provider label looks like a key stores `unknown-model`); fixture D: an attached StudioDocument in a temporary folder with the roll view in tests/gui/test_mg4146_ai_authorship.cpp
- [X] T005 [US1] Set `req.provider` for AI work in `CandidateFlow::apply`, src/orchestration/candidates/candidate_flow.cpp (profile `candidate.<source>`, model `candidateModel`)
- [X] T006 [US1] Pass `orch::approvalAuthorLookup` to the roll: `AuthorshipTracker::update(..., lookup)` in include/midigenesis/pianoroll/authorship.h, src/pianoroll/authorship.cpp, caller src/gui/pianoroll_edit.cpp

## Phase 4: User Story 2 - Create, chart repair and chart patch (P1)

**Independent test**: slots `createNamesModel`, `chartRepairAndMcpPatchNameUnknownModel` (AC-2).

- [X] T007 [US2] Write slot `createNamesModel` (AI panel Create with the mock: approval, provider `ai_verb.create` / `Mock-Claude-Code`, roll marks every note Model; song notes, sections and chart source as the import would give) in tests/gui/test_mg4146_ai_authorship.cpp
- [X] T008 [US2] Write slot `chartRepairAndMcpPatchNameUnknownModel` (MCP `chart.patch` through the MCP server and `studio chart repair` with captured replies, each applied in the candidate list; `studio revision show` prints provider model `unknown-model`); fixture C: a memory store shared by the panels' service, the MCP server and the studio CLI in process in tests/gui/test_mg4146_ai_authorship.cpp
- [X] T009 [US2] Add the optional provider to `importChart` (include/midigenesis/workspace/chart_project.h, src/workspace/chart_project.cpp: with one, kind approval with an approve decision) and pass `{"ai_verb.create", modelLabel(transport label)}` from src/gui/ai_verb_panel.cpp Create

## Phase 5: User Story 3 - The export mark and offline work (P1)

**Independent test**: slots `exportCarriesMark` (AC-3), `variantStaysUnmarked` (AC-4).

- [X] T010 [US3] Write slots `exportCarriesMark` (`studio export --format mid --ai-provenance` in process: marked true, models has `Mock-Claude-Code`) and `variantStaysUnmarked` (an applied variant candidate: no provider, no roll Model mark, export marked false, reason `no_model_written_version`) in tests/gui/test_mg4146_ai_authorship.cpp
- [X] T011 [US3] Pass `orch::approvalAuthorLookup(inv.service)` to `aiProvenanceMark` in src/cli/studio/studio_album_export.cpp

## Phase 6: User Story 4 - Older versions are not shown as the person's (P2)

**Independent test**: slot `oldApprovalsRead` (AC-5).

- [X] T012 [US4] Write slot `oldApprovalsRead` in tests/gui/test_mg4146_ai_authorship.cpp: three approvals stored the old way (no provider; reasons naming an AI candidate, a variant candidate, a missing candidate); roll marks Model, Person, Unknown; export with only the AI one marks, with only the missing one does not; the stored revision records (metadata JSON of `studio revision show` and the record bytes) identical before and after the readers ran

## Phase 7: Polish

- [X] T013 Build `mg_studio_tests` and `midigenesis_studio_core` (and their libraries) only; run the new slots and the targeted areas (`test_ai_verbs_gui`, `test_candidate_flow_gui`, `pianoroll_authorship`, `chart_patch`, `studio_export_ai_provenance`, candidate and authorship tests)
- [X] T014 Planted faults, one build each set, logs in the run folder: (a) provider dropped in `CandidateFlow::apply` → ac01, ac02 (patch, repair) and ac03 fail; (b) Create without provider, variants given a provider, the lookup reading AI work as the person's → ac02 (create), ac04, ac05 fail; restore, rebuild, all pass
- [X] T015 Record the FR/SC/AC table with file:line and test names in specs/4146-mg-4146-ai-edit-recorded-as-ai/tasks.md (converge)

## Dependencies

T001-T003 before every story; US1 (T004-T006) before US3 and US4 (they reuse its fixture); US2 independent of US1 after T003.
Parallel: T004, T007, T008, T010, T012 are the same file (sequential); T002 and T003 touch different files ([P] possible).

## Strategy

MVP is US1 (apply names the model). Tests first, then code, one build, then the planted-fault builds.

## Phase 8: Convergence

- [X] T016 Plant a fault for AC-3 alone (the export mark drops the model name of a version with a provider, src/workspace/ai_provenance.cpp `shownModel(m.provider ? m.provider->model : ...)`) and show ac03 exportCarriesMark fails with it and passes without it; 4146a does not reach ac03 because the AC-5 lookup still reads the kept AI candidate per SC-005 / FR-008 (partial)

## Record (T013-T016, branch fix/mg-4146-4147-authorship)

Build: `mg_studio_tests` (Release, slot 4). Which tests ran on which commit (corrected after the reader's note):
8ba76b1be2: backlog.mg_4146.*, backlog.mg_4147.* and the targeted areas (test_ai_verbs_gui, test_candidate_flow_gui,
test_candidate_decisions_panel, test_composer_*, test_factory_ask, test_session_workspace, test_simple_mode): 24 of 28
passed; the 4 failures were this feature's own two new test slots (test2.log). 8412157d88 (tests only changed since):
backlog.mg_4146.ac06 and backlog.mg_4147.ac01, 2 of 2 (test4.log). Planted runs at 8412157d88 plus the switches: all 9
acceptance tests. Logs in MidiGenesis-tmp/slot-4/mg4147/. Planted faults as directed by the lead on 2026-12-23: environment switches (MG_PLANT_<key>) in one
build, one test run per switch, reverted with no second build; 4146E (T016) in one more switch build. Logs in
MidiGenesis-tmp/slot-4/mg4147/planted/ (summary.txt, one log per switch; "none" and "none2" pass).

| Id | Code (file:line) | Test (slot) | Planted fault, noticed by |
|----|------------------|-------------|---------------------------|
| FR-001 / AC-1 / SC-001 | src/orchestration/candidates/candidate_flow.cpp:94 (candidateModel), :480 (Apply names the model) | ac01 panelApplyNamesModel, listApplyNamesModel | 4146A: panelApplyNamesModel, listApplyNamesModel, chartRepairAndMcpPatchNameUnknownModel |
| FR-002 / AC-1 / SC-002 | src/pianoroll/authorship.cpp:197 (a version with a provider is the model's) | ac01 (roll marks Model) | 4146A (as above) |
| FR-003 / AC-2 / SC-001 | src/gui/ai_verb_panel.cpp:602 (Create names ai_verb.create and the model); src/workspace/chart_project.cpp:146 | ac02 createNamesModel | 4146B: createNamesModel |
| FR-004 / AC-2 / SC-001 | candidate_flow.cpp:98 (ai_verb candidates without a model read unknown-model) | ac02 chartRepairAndMcpPatchNameUnknownModel | 4146A |
| FR-005 / AC-3 / SC-003 | src/workspace/ai_provenance.cpp:24, :38 (the mark names the model; unknown-model shown as "unknown model") | ac03 exportCarriesMark | 4146E (T016): exportCarriesMark, newSongWindowNamesModel |
| FR-006 / AC-4 / SC-002 | candidate_flow.cpp:98 (a candidate that is not AI work names none) | ac04 variantStaysUnmarked | 4146B: variantStaysUnmarked |
| FR-007 / AC-5 / SC-004 | candidate_flow.cpp:102 (approvalAuthorLookup), :124; ai_provenance.cpp:40; src/gui/pianoroll_edit.cpp:369; src/cli/studio/studio_album_export.cpp:281 | ac05 oldApprovalsRead | 4146B: oldApprovalsRead |
| FR-008 / SC-005 | every AC has its planted fault; mock backends only | all slots | 5 switches (4146A..E), each noticed |
| FR-009 / AC-6 | src/gui/ai_new_song_window.cpp:91, :124 (New song names the model, not an import); src/gui/factory_ask_view.cpp:317 (Open passes the plan's arm); src/gui/studio_shell.cpp:1925 | ac06 newSongWindowNamesModel, factoryOpenNamesModel (through the view: model changed, then disconnected, before Open) | 4146C: newSongWindowNamesModel, factoryOpenNamesModel; 4146D (Open reads the arm at click time): factoryOpenNamesModel ("other-model"); 4146B: newSongWindowNamesModel |


## Record, round 2 run (branch fix/mg-4146-4147-locks-merge, after the gate on main 5a4c65af3e, lead's build go)

Build: all targets, Release, slot 4, at e1a5989509 with the planted switches (build8.log); after the reconfigure that
registers slot lockAfterDraftTakesOtherPath in backlog.mg_4147.ac01, `mg_studio_tests` again at 2396c13eb3 with the
switches (build9.log, build10.log). 2396c13eb3 changes only the test file (the slot failed without any switch: the
one-track song had no untouched track; it now adds a second track, chords and a second section and requires each lock
kind on a changed part). An earlier run of the switches (planted2/) used the list of tests from before the reconfigure,
so ac01 did not run that slot; it is replaced by the run below.

Which tests ran on which commit: at 2396c13eb3 with the switches (switch code built in, every switch off), the 118 tests
of `locks-follow-up-regex.txt` plus `backlog\.mg_414[67]\.|test_mg414[67]`: 118 of 118 passed (t118.log). At the same
build, one run of the 9 acceptance tests (backlog.mg_4146.ac01..ac06, backlog.mg_4147.ac01..ac03) per switch
(planted3/, planted3-summary.txt): no switch, 9 of 9 passed. Then the 9 src files were reverted with `git checkout`
(no second build) and `git grep MG_PLANT_ -- src include` finds nothing. Logs in MidiGenesis-tmp/slot-4/mg4147/.

| Switch | Planted fault | Noticed by (failing slots) |
|--------|---------------|----------------------------|
| 4146A | provider dropped in CandidateFlow::apply | ac01 panelApplyNamesModel, listApplyNamesModel; ac02 chartRepairAndMcpPatchNameUnknownModel |
| 4146B | Create without provider, variants given one, the lookup reading AI work as the person's | ac02 createNamesModel; ac04 variantStaysUnmarked; ac05 oldApprovalsRead; ac06 newSongWindowNamesModel |
| 4146C | the New song window records the song as a file import with no model | ac06 newSongWindowNamesModel, factoryOpenNamesModel |
| 4146D | factory Open reads the arm chosen when Open is clicked, not the plan's arm | ac06 factoryOpenNamesModel |
| 4146E | the export mark drops the model name | ac03 exportCarriesMark; ac06 newSongWindowNamesModel |

5 of 5 switches noticed.
