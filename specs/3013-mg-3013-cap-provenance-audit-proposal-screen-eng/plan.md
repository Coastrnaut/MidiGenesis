# Implementation Plan: MG-3013 Staged change roles and unfinished roles

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free helper in the orchestration specialists module, `orch::roleCompletions(roleOrder, usage, outcomes, status)`, returns each role of the run order with finished / unfinished and a reason code (step_budget, not_started, answer_cut_off), plus `orch::roleCompletionText(...)` ("All roles finished." or "Not finished: bass_specialist (skipped: the step budget ran out), ..."). It is declared in include/midigenesis/orchestration/coordinator.h next to `roleOutcomeOf` (line 182) and implemented in src/orchestration/coordinator.cpp, because it reads `SessionUsage`, `RoleOutcome` and `SessionStatus`, which specialist_stage.h does not include (it includes only role.h and state.h). `orch::roleCellText(role, kind)` gives "role not recorded" (or "person" for a milestone) for an empty role. The studio uses them in: `ComposerSessionService::finishRefresh` (composer_session.cpp:632, song line then roles line), `proposalRows` (659, empty role text), `buildRecord` (690-703, skipped + reason instead of "done"), `AiSongFlow::composerUpdated` (ai_song_flow.cpp:545, separate sentences), `ApprovalInboxPanel::refresh` (approval_inbox_panel.cpp:153 and 168, role cell), `ProposalDetailPanel` header (proposal_detail_panel.cpp:89). `ws::SessionTask` gains an optional `reason` (session_record.h:31) read and written by src/workspace/session_record.cpp only when non-empty.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the studio parts; the helper and the record are mg_core (Qt-free)
**Primary Dependencies**: `orch::Coordinator::roleOrder()`, `usage().skippedRoles`, `usage().startedRoles` (coordinator.h:194-195), `roleOutcomes()` with `RoleOutcome::truncatedResponses` (coordinator.h:171-181, 234), `orch::SessionStatus` (184); `ws::SessionTask`/`sessionRecordFromJson` (`text()` returns true for a missing key, session_record.cpp:15-20); `orch::InboxItem::role` and `InboxItemKind` (approval_inbox.h:30-60)
**Testing**: `core.role_completion` (new mg_core_tests program, planted inputs), `core.workspace_session_record_standalone` (extended: reason round trip, missing reason, byte identity), `backlog.cap_3013.ac01_*` studio slots in test_composer_session.cpp, test_approval_inbox_panel.cpp, test_proposal_detail_panel.cpp, test_ai_song_flow.cpp (offline coordinator, no provider)
**Constraints**: stored records replay unchanged; fully finished sessions write the same bytes; no provider calls; no change to what is sent
**Scale/Scope**: about 3 h; split 3013a (role cells, US1) / 3013b (completion, record, US2)

## Constitution Check

- Qt-free core: the helper and record change live in mg_core: PASS
- Offline default, no silent fallback, no spend in tests: PASS (offline coordinator only)
- Accessible text and non-colour cues: role in accessible text, roles line in words: PASS
- Stored data compatibility (old records load unchanged): PASS
Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/coordinator.h           # RoleCompletion, roleCompletions, roleCompletionText, roleCellText
src/orchestration/coordinator.cpp
include/midigenesis/workspace/session_record.h            # SessionTask::reason
src/workspace/session_record.cpp
src/gui/composer_session.cpp, src/gui/ai_song_flow.cpp, src/gui/approval_inbox_panel.cpp, src/gui/proposal_detail_panel.cpp
tests/core_standalone/role_completion_check.cpp (new), tests/core_standalone/workspace_session_record_check.cpp
tests/gui/test_composer_session.cpp, test_approval_inbox_panel.cpp, test_proposal_detail_panel.cpp, test_ai_song_flow.cpp
```

**Structure Decision**: the helper next to roleOutcomeOf in the coordinator (its inputs are coordinator types; no new include cycle); no new GUI class.

## Complexity Tracking

None.
