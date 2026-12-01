# Implementation Plan: MG-473 Agent handoff view

**Branch**: `473-mg-473-agent-handoff-view` (worktree branch `worktree-agent-aa230ad7124b2003a`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/473-mg-473-agent-handoff-view/spec.md`

## Summary

Qt-free read model `include/midigenesis/orchestration/agent_handoff.h` / `src/orchestration/agent_handoff.cpp` and an
undocked Qt `AgentHandoffPanel`.

`buildHandoffView(song, sessions, session)`:
1. `SessionService::load` (tasks in queue order with state, assignment, prerequisites by key).
2. One reader: `taskDependencies(session)` -> stored edges (ids mapped to keys, row order); `revision(base)` -> base
   sequence; `sessionDecisions(reader, session)` -> newest patch decision per candidate record.
3. Head of the session's branch (`song.snapshot(branch id)`) -> `baseIsHead`.
4. Per task: `AssignmentService::history` -> hand-off history; `listCandidates` -> outputs with decision, result
   version, recorded summary (`candidateRationale`, MG-455) and stale flag; `task.result` events (`eventsFor`) ->
   outcomes with issue codes; `staleLabels` (MG-364) -> stale labels of the task and its candidates; prerequisites with
   their state and approved result versions; dependents from the stored edges.
5. Damaged records become notes.

`traceUpstream(view, key)` / `traceDownstream(view, key)`: breadth-first over the stored edges, returned in queue order;
unknown key -> `orch.handoff.unknown`.

`AgentHandoffPanel` (src/gui): table (Task, Role, State, Base version, Outputs, Stale) with non-colour stale words
("stale", "behind the branch"), detail text of the selected task (inputs, hand-offs, outputs, edges, upstream and
downstream trace), full text and status.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-359 sessions and dependency rows; MG-360 `AssignmentService::history`; MG-363
`listCandidates`; MG-364 `staleLabels`; MG-362 task.result payload; MG-367 `sessionDecisions`; MG-455
`candidateRationale`, `kRationaleHeading`, `kRationaleDisclaimer`.

**Storage**: none (read only); no migration.

**Testing**: `core.agent_handoff` (Qt-free, mode fixture): plan approved; bass@s01 candidate approved (result version);
bass@s02 candidate undecided with a recorded summary; a summarized and a quarantined task.result recorded for
rhythm@s01; one system reassignment of expression@s03 to a pp_ profile; a manual edit then stale labels recorded with
`invalidateTaskCandidates` and `recordStaleLabels`; oracle on every field; edges equal stored rows; traces equal a
hand-computed oracle from the plan; `baseIsHead` false after the edit; unknown key refused; damaged task.result payload
as note; viewing writes nothing; no reasoning claims; 64-task timing smoke < 2 s (Release). `test_agent_handoff_panel`
(offscreen): names, rows, stale words, detail of the selected task, keyboard selection.

**Constraints**: Qt-free core, no network, no transcripts.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| V Test-first | Pass: red phase before implementation. |
| VI Honest claims | Pass: only stored records; mock and native outputs labelled from records; summaries labelled. |
| VII Provenance | Pass: S852 registered. |
| Studio 2.0 (handoff reads structured state; no private reasoning; durable task DAG) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/agent_handoff.h, src/orchestration/agent_handoff.cpp
src/gui/agent_handoff_panel.{h,cpp}
tests/core_standalone/agent_handoff_check.cpp, tests/agent_insight.cmake, tests/gui/test_agent_handoff_panel.cpp
docs/round3/research/mg-473-agent-handoff-view.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Read only: one session load, one reader snapshot for edges, revisions and decisions, per-task reads through the
existing services (each its own snapshot). The UI thread only calls the read model.

## Divergence note

MG-468 (role task cards, parallel agent) may show the same per-task fields (role, state, provider, base). This feature
keeps its own read model; the lead may merge both into one task-state view model later.

## Complexity Tracking

None.
