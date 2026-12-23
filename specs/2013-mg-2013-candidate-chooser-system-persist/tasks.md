---
description: "Task list for MG-2013 Waiting candidates survive unrelated edits; CLI and studio decide alike"
---

# Tasks: MG-2013 (CAP-0438, AC-1 and AC-2)

**Tests**: required by the ledger acceptance.

**Feature CTest regex**: `^orchestration\.candidate_rebase_unrelated$|^candidate\.cli_gui_parity$|^core\.approval_inbox$`
(part 1 alone: `^orchestration\.candidate_rebase_unrelated$|^core\.approval_inbox$`; part 2 alone: `^candidate\.cli_gui_parity$`)

**Planted faults** (test drivers only):
- AC-1 F1 (ledger fault "refused as stale"): the driver runs only `buildApprovalInbox` (no `rebaseWaiting`) and then `decide(approve)`; it must see `ws.service.stale` and report that the rebase step was skipped.
- AC-1 F2: an edit in bar 10 of the same track (inside the candidate's bars 9-12) must give a `write` reason "Bass@10" and no rebase; a whole-track property change on Bass must give `track:Bass`.
- AC-1 F3: a second `rebaseWaiting()` run adds no candidate and no record.
- AC-2 F1 (ledger fault "CLI commits the whole candidate"): the driver compares a plain CLI promote (no `--part`, the old whole-candidate merge) with the panel-equivalent one-track selection; the hashes must differ and the parity check must report the mismatch (proves it detects granularity drift).
- AC-2 F2: an unsafe selection applied through the CLI is refused with `cand.partial.unsafe`; nothing is written.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/rebase_unrelated_check.cpp printing `rebase_unrelated_check: OK`, modelled on tests/core_standalone/approval_inbox_check.cpp (memory store, one session, a waiting Patch candidate on bars 9-12 of track Bass, native engine, no provider)
- [ ] T002 Register `orchestration.candidate_rebase_unrelated` in tests/composer_review.cmake after `core.approval_inbox` (mg_test_program mg_core_tests rebase_unrelated_check, link mg_core, mg_apply_flags, PASS_REGULAR_EXPRESSION "rebase_unrelated_check: OK", TIMEOUT 300)
- [ ] T003 [P] Create tests/workspace_qt/test_ws_cli_selection.cpp (QtTest, links mg_ws_cli, calls `run(args, out, err, in)` of src/cli_ws/ws_cli.h on a temporary project) and register it in tests/workspace_cli.cmake: `mg_add_qtest(mg_qt_tests test_ws_cli_selection workspace_qt/test_ws_cli_selection.cpp)`, `target_link_libraries(test_ws_cli_selection PRIVATE mg_ws_cli)`, `add_test(NAME candidate.cli_gui_parity COMMAND mg_qt_tests test_ws_cli_selection cliMatchesPanel)` with TIMEOUT 300 and the same ENVIRONMENT (PATH, QT_QPA_PLATFORM=offscreen, QT_PLUGIN_PATH) as the other ws_cli tests there

## Phase 2: Foundational

- [ ] T004 Ensure the shared re-check helper exists in src/orchestration/approval_inbox.cpp (MG-2010 T004: the body of `previewReplacement` after its actor and stale checks); if MG-2010 has not landed, extract it here exactly as MG-2010 T004 describes

## Phase 3: User Story 1 - unrelated edits do not strand candidates (P1, part 1)

**Independent test**: `orchestration.candidate_rebase_unrelated`.

- [ ] T005 [US1] Declare `Result<std::vector<ReplacementPreview>> ApprovalInboxActions::rebaseWaiting();` in include/midigenesis/orchestration/approval_inbox.h and implement it in src/orchestration/approval_inbox.cpp: rebuild the inbox, for each Patch item with `stale && replacedBy.empty()` call the helper as `TaskActorKind::System`; decide and approve nothing; if MG-2010 landed, make `repreviewEquivalent()` call `rebaseWaiting` filtered to `equivalentHead`
- [ ] T006 [US1] Driver: edit a note in bar 2 of Bass (manual edit through the person's bridge), run `rebaseWaiting`; expect one Offered preview, replacement notes equal to the original's changed notes, original `replacedBy` set, `decide(approve)` on the replacement succeeds and main = edited song plus the candidate's notes; then F1-F3 and a read-only store (`MemoryWorkspaceStore::setReadOnly(true)`) giving `recorded == false`

## Phase 4: User Story 2 - CLI and studio decide alike (P2, part 2)

**Independent test**: `candidate.cli_gui_parity`.

- [ ] T007 [US2] In src/cli_ws/ws_cli.cpp add `tracks`, `bars`, `preview-hash`, `label` value options and `part`, `chords`, `sections` flags to the `"promote"` entry of the option table; in `cmdMergeOrPromote` (promote only), when `part`, `tracks`, `bars`, `chords` or `sections` is given (`--part` alone = empty `AcceptanceSelection`, the whole candidate), parse bars with `ws::parseMergeBars`, tracks as comma-separated numbers (`ws.cli.usage` on bad input), build `orch::AcceptanceSelection` and call `orch::previewSelection(svc, into, candidate, hash, sel)`; without `--apply` print the preview JSON of contracts/cli-selection.md and write nothing
- [ ] T008 [US2] Apply path: require `--base` and `--preview-hash` (`ws.cli.usage` otherwise), attach the person `DocumentBridge` on the target as the existing promote apply does, call `orch::acceptSelection(person, preview, previewHash, label)` with default label "accept part of candidate"; map refusals through `exitCodeFor`; without selection options keep the `ws::runMergeAction` path byte-identical
- [ ] T009 [US2] Test `cliMatchesPanel`: two copies of one project; on copy A run the CLI preview and apply for selections (`--part` whole, `--tracks 1`, `--tracks 1,2 --bars 3-6`); on copy B call `orch::previewSelection` + `orch::acceptSelection` with the same selection and the panel's label (src/gui/candidate_decisions_panel.cpp); assert equal new head envelope hashes and equal decision kind and rationale; then AC-2 F1 and F2

## Phase 5: Polish

- [ ] T010 Run the feature regex through the test token; `core.approval_inbox`, `test_ws_cli` and the existing selective-acceptance tests pass unchanged
- [ ] T011 Splits for the lead: part 2 = US2 (T003, T007-T009) as MG-2013 part 2; part 3 = MCP `song.promote` selection; studio window slot = src/gui/approval_inbox_panel.cpp calls `rebaseWaiting` after refresh

## Dependencies

T001-T002, T004, then T005-T006 (US1). T003, then T007-T009 (US2), independent of US1. MG-2010 first if possible (T004).

## Implementation Strategy

MVP = US1 (part 1, about 1.5 h). US2 is the proposed part 2 (about 2.5 h).
