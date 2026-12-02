# Implementation Plan: MG-553 New user workflow

**Branch**: `worktree-agent-ad2e94b6b074f298b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Two journeys on the MG-552 harness (`tests/tools/task_harness/journeys_new_user.cpp`): `new_user` (default first
launch without a workspace folder: describe, create, listen, cancel-save probe, save to a project file) and
`new_user_workspace` (launch on a new song workspace folder as a counted step, describe, create, listen, Ctrl+S).
The harness gains a launch mode per journey, a counting credential store and per-run acceptance records
(`no_credentials`, `workspace_before_compose`: met / not_met / gap). The checker validates acceptance records.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Python 3.10+
**Primary Dependencies**: MG-552 harness, mg_gui (MainWindow, SimpleComposePage, QFileDialog non-native offscreen)
**Storage**: temporary song workspace folder (workspace path) or a project file in the run folder (legacy path)
**Testing**: `usability.task_success_checker` (fixture count 12 -> 14), `usability.task_success_smoke` (all journeys),
`usability.task_success_record` (MG-552 record) and `usability.new_user_record` (MG-553 record)
**Target Platform**: Windows x64 Release, offscreen
**Constraints**: no network, no provider, empty credential store; no studio code change expected

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (test tool only) |
| III Offline / credentials | Pass: the journey proves zero credential writes and prompts |
| V Test-first | Pass: checker cases for acceptance records first; red run before the journeys exist |
| VI Honest | Pass: missing in-app workspace creation recorded as a gap (owner MG-448), never as met |
| Studio 2.0 durability | Pass: the workspace oracle reads the database file and committed token before composing |

## Design

- `Journey::launch`: `Workspace` (default, opened untimed), `Legacy` (opened untimed without a workspace folder),
  `Timed` (the journey opens the studio itself as a counted `launch` step).
- `Harness::openStudio(bool withWorkspace)`; the counting store (`reads`, `writes`) is created per run and survives
  window reopen within a run; `credentialReads()`, `credentialWrites()`.
- `Harness::acceptance(condition, status, evidence)` adds `{condition, status, evidence}` to the run (`acceptance`
  array in the report). Rules (checker): status in {met, not_met, gap}; `not_met` => run `failed`; `gap` => the run
  has a gap step.
- `new_user` (Legacy): step `describe` (type into the description; the first-run focus puts the caret there, so no
  click when it has focus), `create`, `listen`, gap `create_song_workspace` (owner MG-448: the quick-start wizard is
  not reachable in the shell), `save_cancel_probe` (Ctrl+S, the dialog is cancelled: no file, song kept =
  refused_expected), `save` (Ctrl+S, type the file name, Return). Oracles: notes, the saved file loads with the same
  song, credentials (writes 0), no network. Acceptance: no_credentials met; workspace_before_compose gap.
- `new_user_workspace` (Timed): step `launch` (open the studio on a new song workspace folder; primary, no pointer
  input), then the oracle snapshot before composing (attached, writable, `workspace.sqlite` exists, committed token
  non-empty), `describe`, `create`, `listen`, `save` (Ctrl+S; status reports the committed version). Oracles:
  history +1 after the initial version, stored for a second reader, credentials, no network. Acceptance: both met.
- Save dialog: the non-native QFileDialog is pointed at the run's `out` folder (documented, not counted), then the
  file name field is clicked and typed.

## Project Structure

```text
tests/tools/task_harness/harness.h, harness.cpp, main.cpp (launch mode, counting store, acceptance)
tests/tools/task_harness/journeys_new_user.cpp
scripts/task_success_check.py (+ acceptance rules), tests/fixtures/usability/task_success_accept_*.json
tests/usability.cmake (sources, record test)
docs/round3/evaluation/task-success.md (MG-553 section), docs/round3/research/new-user-workflow.md
.autonomy/evidence/MG-553/
```

## Complexity Tracking

None.
