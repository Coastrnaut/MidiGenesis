# Implementation Plan: MG-474 Task conflict view

**Branch**: `474-mg-474-task-conflict-view` (worktree branch `worktree-agent-aa230ad7124b2003a`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/474-mg-474-task-conflict-view/spec.md`

## Summary

Qt-free `include/midigenesis/orchestration/task_conflicts.h` / `src/orchestration/task_conflicts.cpp` and an undocked
Qt `TaskConflictPanel`.

- `buildTaskConflictView(song, sessions, session)`: loads the session; scope overlaps = every task pair with
  `graph.independent(a, b)`, overlapping assignment regions and intersecting track scopes (empty = all), with shared
  bars and tracks; pending candidates = `listCandidates` per task minus records named by a patch decision
  (`sessionDecisions`) and minus `supersededRecords`; each candidate's change items = its stored footprint strings plus
  `note:<id>` for every id removed or modified by its stored patch (`loadCandidate`); proposal conflicts = pairs of
  pending candidates of different tasks sharing an item (equal strings, "*" with anything, "track:X" with "X@n");
  recorded conflicts = `conflictRecords` per task. Damaged records become notes. Stores nothing.
- `TaskConflictActions`: `compare(a, b)` = MG-454 `compareCandidates` (stores nothing); `rebase(session, record)` =
  MG-365 `rebaseCandidate` with `readSetFor(task)` and `ingestScopeOf(assignment)` against the session branch head;
  `reject(session, record, actor, rationale)` = the approval inbox item of that candidate decided with
  `DecisionChoice::Reject` through `ApprovalInboxActions` (person only; `orch.conflicts.not_waiting` when the candidate
  is not waiting for a decision). `conflictActions()` returns exactly {compare, rebase, reject}.
- `TaskConflictPanel` (src/gui): overlaps table, conflicts table, Compare / Rebase A / Rebase B / Reject A / Reject B
  buttons with mnemonics for the selected conflict, result text, full text and status.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-358/359 graph and sessions; MG-360 scopes; MG-363 `listCandidates`, `loadCandidate`;
MG-364 `readSetFor`; MG-365 `rebaseCandidate`, `conflictRecords`, `supersededRecords`; MG-362 `ingestScopeOf`; MG-367
`sessionDecisions`; MG-454 `buildApprovalInbox`, `ApprovalInboxActions`, `compareCandidates`.

**Storage**: none new; rebase and reject write only what MG-365 and the mode decisions write.

**Testing**: `core.task_conflicts` (Qt-free, guided mode fixture): plan approved, foundation run; candidates for
bass@s02 (Bass@5), rhythm@s02 (Bass@5) and expression@s03 (Bass@13); overlap oracle (pairs, bars, tracks); exactly one
proposal conflict {bass@s02, rhythm@s02} with "Bass@5"; compare stores nothing; rebase unchanged; reject bass@s02's
candidate removes the pair and writes one decision; agents/system refused; manual edit of bar 18 then rebase
expression@s03 -> rebased (original kept, successor listed, original superseded); manual edit of bar 5 then rebase
rhythm@s02 -> conflict recorded and listed; read-only refusals; damaged record note; exactly three actions; 64-task /
64-candidate timing smoke < 2 s (Release). `test_task_conflict_panel` (offscreen).

**Constraints**: Qt-free core, no network, no automatic merge.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| V Test-first | Pass. |
| Studio 2.0 (no automatic merge of conflicting notes; person-only approval; all changes through compare-and-commit) | Pass: no merge action; reject is a person decision; rebase only replays a non-overlapping patch (MG-365). |
| VII Provenance | Pass: S853 registered. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/task_conflicts.h, src/orchestration/task_conflicts.cpp
src/gui/task_conflict_panel.{h,cpp}
tests/core_standalone/task_conflicts_check.cpp, tests/agent_insight.cmake, tests/gui/test_task_conflict_panel.cpp
docs/round3/research/mg-474-task-conflict-view.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Viewing: reads only. Rebase and reject: the existing single store transactions of MG-365 and the mode decisions.

## Divergence note

MG-385 (version merge conflicts) handles conflicts between versions; this view handles conflicts between task
proposals. Both stay separate; the shell may show them side by side.

## Complexity Tracking

None.
