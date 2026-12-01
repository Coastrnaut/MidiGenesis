# Implementation Plan: MG-476 Stage history

**Branch**: `476-mg-476-stage-history` (worktree branch `worktree-agent-aa230ad7124b2003a`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/476-mg-476-stage-history/spec.md`

## Summary

Qt-free `include/midigenesis/orchestration/stage_history.h` / `src/orchestration/stage_history.cpp` and an undocked Qt
`StageHistoryPanel`.

`buildStageHistory(song, sessions, session)`:
1. `SessionService::load` (record with branch, creation time, current stage, status).
2. One reader: `eventsFor(session)` (stored order) -> entries: `session.created` (kind created), `session.stage`
   (from -> to, actor), `session.mode`, `session.status` (from -> to, actor, reason), `mode.decision`
   (`modeDecisionFromJson`: subject, choice, rationale, task, candidate, actor "user"), other kinds listed by kind with
   their stored actor field if any; malformed payloads -> notes.
3. `events(limit)` filtered to `checkpoint.created` whose payload branch is the session's branch id and whose time is
   not before the session's creation -> checkpoint entries (reason, version, actor) merged by time (stable; session
   events first on ties). When the scan returns the full limit (100000 events), a note says older checkpoints may lie
   beyond the scan limit; nothing is omitted silently.
4. Stage rows from the `session.stage` entries only (completed / skipped / current / not reached; started and completed
   time and actor); "done" completed when a `session.status` entry moved to completed.
5. `text()` uses `ws::formatUtc` for every time. Stores nothing.

`StageHistoryPanel` (src/gui): stages table (Stage, Status, Started, Completed), timeline table (Time, Kind, Actor,
Detail), full text, status.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-359 `SessionService` (stage, status, mode events), MG-367 `modeDecisionFromJson`,
MG-342/343 `checkpoint.created` events, `ws::formatUtc`.

**Storage**: none; no migration.

**Testing**: `core.stage_history` (Qt-free): guided session (StepClock times); plan decision approve; checkpoints on
main (manual and stage) and one on another branch (excluded); stages plan -> foundation -> sections by the system; a
person's jump sections -> review (arrangement skipped); a patch decision; pause and resume; oracle over every entry
(time, kind, actor, detail) equal to the stored events; stage rows; a session with no stage change shows only plan
current; succeeded tasks create no completion; malformed session event note; reopen byte-identical; read-only works;
1000-entry timing smoke (< 1 s Release). `test_stage_history_panel` (offscreen).

**Constraints**: Qt-free core, no network, no recomputation.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free, deterministic core | Pass: same records give the same text. |
| V Test-first | Pass. |
| VI Honest claims (no invented history) | Pass: entries only from stored events; no estimates. |
| VII Provenance | Pass: S855 registered. |
| Studio 2.0 (durable task DAG, real provenance, no invented progress) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/stage_history.h, src/orchestration/stage_history.cpp
src/gui/stage_history_panel.{h,cpp}
tests/core_standalone/stage_history_check.cpp, tests/agent_insight.cmake, tests/gui/test_stage_history_panel.cpp
docs/round3/research/mg-476-stage-history.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Read only: one session load and one reader snapshot.

## Divergence note

MG-470 (timeline task events, parallel agent) shows task transitions on the musical timeline; this feature shows
session-level stages, checkpoints and decisions. Both read the same events; the lead may unify the event readers.

## Complexity Tracking

None.
