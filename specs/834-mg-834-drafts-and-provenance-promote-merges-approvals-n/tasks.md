# Tasks: Drafts and provenance: promote merges, approvals name their author, compose rounds run

**Input**: Design documents from `specs/834-mg-834-drafts-and-provenance-promote-merges-approvals-n/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/drafts-provenance.md, quickstart.md

**Tests**: required (preamble S5, test-first). Named tests: `gui.r6_promote_merges_main_edits`,
`core.r6_approval_provenance`, `cli.r6_compose_rounds_run`. Each test task is written and run (failing) before the
implementation it guards. Existing suites named as prefixes only stay green (`core.`, `gui.`, `cli.`, `workspace.`).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create the test folder tests/r6/drafts_provenance/ with a README comment header in each test source naming MG-834 (R6-258), RP-178 F5-07/F5-08/F5-09, Qt-free/offscreen, no network, 0 USD
- [X] T002 Remove the temporary MG834_DEBUG trace (diagnosis of research.md R3) from src/orchestration/revision_specialist.cpp before any commit of source files

## Phase 2: Foundational

- [X] T003 Register the three named tests: `core.r6_approval_provenance` (mg_core_tests program r6_approval_provenance_check) in tests/core/CMakeLists.txt; `gui.r6_promote_merges_main_edits` (mg_studio_tests program test_r6_promote_merges_main_edits, offscreen, RUN_SERIAL, TIMEOUT 300) in tests/qt/CMakeLists.txt; `cli.r6_compose_rounds_run` (mg_core_tests program r6_compose_rounds_run_check, `-DWS` path of midigenesis_ws as argument, Qt bin on PATH, TIMEOUT 900) in tests/cli/CMakeLists.txt inside `if(TARGET midigenesis_ws)`; re-run `cmake --preset windows-msvc`

## Phase 3: User Story 1 - Promoting a draft keeps my later main edits (P1) MVP

**Goal**: studio promotion merges the draft into main (FR-001..FR-005).
**Independent Test**: `gui.r6_promote_merges_main_edits`.

- [X] T004 [US1] Write tests/r6/drafts_provenance/test_promote_merges_main_edits.cpp (offscreen studio over a temporary workspace, mode-session fixture tests/core_standalone/session_mode_fixture.h): slot `keepsMainEditAfterFork` (draft staged candidate + person's note added on main after the fork; Promote draft in Run controls; main head contains both the draft's note and the main note; one new main version; promote decision recorded; status says merged and main edits kept), slot `fastForwardEqualsDraft` (main unchanged since fork; main equals the draft exactly), slot `conflictRefused` (main and draft change the same note differently after the fork; refused, status text names `ws.merge.conflicts` count/items and "Main is unchanged", main head unchanged), slot `confirmationText` (confirmation text describes the merge; the "Pro&mote draft..." button keeps its accessible name). Run it: it fails on keepsMainEditAfterFork and conflictRefused (main note dropped)
- [X] T005 [US1] Add `PromotionSummary` and the merge contract to include/midigenesis/orchestration/collaborative_mode.h and implement it in `promoteDraft` in src/orchestration/collaborative_mode.cpp: `ws::stageMerge(song, main id, draft head id)`; fast forward (merge base == main head) commits the draft envelope exactly; otherwise refuse `ws.merge.conflicts` ("<n> conflict(s) between the draft and main since the draft started: <kind> <identity> (<reason>), ... (at most 8)") or commit `StagedMerge::proposed`; kind merge, second parent draft head, promote decision; summary out-parameter
- [X] T006 [US1] Pass the optional `PromotionSummary*` through `AutonomousMode::promote` (include/midigenesis/orchestration/autonomous_mode.h, src/orchestration/autonomous_mode.cpp) and `CollaborativeMode::promote` (collaborative_mode.h/.cpp)
- [X] T007 [US1] Update the Run controls texts: confirmation in src/gui/session_controls_bar.cpp and the promoter's success text (merged with n changes taken / fast forward) in src/gui/studio_shell.cpp per contracts/drafts-provenance.md
- [ ] T008 [US1] Build Release, run `gui.r6_promote_merges_main_edits` plus `core.autonomous_mode`/`core.collaborative_mode` and `gui.test_journey_followups`-style existing promotion suites (prefix runs `-R "autonomous_mode|collaborative_mode|journey_followups"`); commit WIP

## Phase 4: User Story 2 - Each approved change names who made it (P2)

**Goal**: per-proposal author recorded with approvals and candidates (FR-006..FR-009).
**Independent Test**: `core.r6_approval_provenance`.

- [X] T009 [US2] Write tests/r6/drafts_provenance/approval_provenance_check.cpp (Qt-free): a scripted mock provider (counted, kind mock, answers the lead composer suggestion schema and a commentary) with a brief and `providerCallsPerSession = 1`: the lead plan proposal's author is provider (mock flag, provider name, model), every later proposal (offline roles) is offline engine; `approvalProviderRef` gives `{offline, offline-engine}` for offline engine, none for person, `{session profile, model}` for provider (mock profile kept); a session without a provider gives offline engine for all; `Coordinator::submit` gives person; an approval committed through a `ws::DocumentBridge` in a temporary in-memory workspace with that reference stores profile `offline` for the offline proposal (revisionMetadata). Prints "r6_approval_provenance_check: OK". Run it: fails to compile/fails before T010
- [X] T010 [US2] Add `ProposalAuthorKind`, `ProposalAuthor` (fields kind, provider, model, mock; `label()` = "offline engine" | "person" | "<provider> <model>"), `SessionProposal::author`, `approvalProviderRef` to include/midigenesis/orchestration/coordinator.h; implement in src/orchestration/coordinator.cpp: StepOutput carries a per-proposal author (lead plan from its provenance when source is model/mock with no fallback reason; tool-loop proposals from the step provenance; all other role proposals offline engine); `submit` takes an optional author (default person); `toJson` writes `"author"`
- [X] T011 [US2] Use the proposal author in src/gui/composer_session.cpp: `approveRow` records `approvalProviderRef(p.author, providerProfile_, providerModel_)` and the session candidate save uses the same reference
- [ ] T012 [US2] Build Release, run `core.r6_approval_provenance` and the coordinator/composer suites (`-R "orch_coordination|composer_session|role_tool_use|orchestration"`); commit WIP

## Phase 5: User Story 3 - Compose revision rounds run, and a stop says why (P3)

**Goal**: rounds run on the default song; stop reason, detail and rounds run are reported (FR-010..FR-013).
**Independent Test**: `cli.r6_compose_rounds_run`.

- [X] T013 [US3] Write tests/r6/drafts_provenance/compose_rounds_run_check.cpp (Qt-free C++ program that runs midigenesis_ws through the shell in fresh temporary workspaces and parses the JSON with mg_core's JSON reader): `create` + `compose --rounds 2 --seed 7 --json` gives review stage jobs >= 1, merged >= 1, non-empty draft branch, `rounds_run >= 1`, non-empty `critique_stop` and `critique_detail`, `main_unchanged` true, exit 0; `compose --rounds 3 --seed 1 --preset pop --json` reports `critique_stop`, `critique_detail` (non-empty; names `orch.revision.infeasible` and "findings left" when the stop is no_candidate) and `rounds_run`; text output of `--rounds 2 --seed 7` contains "of 2 rounds ran"; `--rounds 0` has no review stage and "critique stop: none". Prints "r6_compose_rounds_run_check: OK". Run it: fails before T014-T016
- [X] T014 [US3] Give the critique loop a regeneration plan in src/orchestration/full_song_workflow.cpp (`critiquePlanFor`: decompiled draft, recorded track engines, exact-note directives removed) and match plan sections by name, else identical bars, in src/orchestration/revision_specialist.cpp (engine read from the matched plan section)
- [X] T015 [US3] Add `critiqueDetail` and `roundsRun` to `FullSongReport` (include/midigenesis/orchestration/full_song_workflow.h; JSON `critique_detail`, `rounds_run` in src/orchestration/full_song_workflow.cpp; detail = stop detail plus " (<n> findings left)" from the stop record)
- [X] T016 [US3] Print the stop, "<rounds run> of <N> rounds ran" and the detail in the text output of `cmdCompose` in src/cli_ws/ws_cli.cpp (JSON carries them through the report); exit codes unchanged
- [ ] T017 [US3] Build Release, run `cli.r6_compose_rounds_run` and the existing compose suites (`-R "compose|full_song|revision|critique"`); commit WIP

## Phase 6: Polish and cross-cutting

- [ ] T018 Test-count check: `ctest --preset windows-msvc-release -N -R "^(gui\.r6_promote_merges_main_edits|core\.r6_approval_provenance|cli\.r6_compose_rounds_run)"` gives Total Tests: 3
- [ ] T019 Merge main (commit at once), build Release, run the named tests with `R6RX='^^(gui\.r6_promote_merges_main_edits^|core\.r6_approval_provenance^|cli\.r6_compose_rounds_run)'` and the full Release ctest (`-j 8`, below-normal); rerun load-related timeouts alone
- [X] T020 Core-release build and tests: skipped in the slot (lead override B6, the gate builds and tests the Qt-free core); report "skipped (B6, gate covers)"
- [ ] T021 Write .autonomy/evidence/MG-834/drafts-provenance.md (commands, exit codes, log sha256, revision) with the test logs beside it
- [ ] T022 Checklist count: `grep -c "\- \[ \]" specs/834-mg-834-drafts-and-provenance-promote-merges-approvals-n/checklists/*.md` prints 0 for every file
- [ ] T023 Final report (P9) to the lead

## Dependencies

- T001-T003 before every story. US1 (T004-T008), US2 (T009-T012) and US3 (T013-T017) are independent of each other
  (disjoint files except the test registration in T003). Polish after all stories.

## Parallel examples

- Test sources T004, T009, T013 are on disjoint files and could be written in parallel; builds are serialized in the slot.

## Implementation strategy

- MVP: US1 (no lost work). Then US2 (provenance), then US3 (rounds). Commit WIP after each phase.
