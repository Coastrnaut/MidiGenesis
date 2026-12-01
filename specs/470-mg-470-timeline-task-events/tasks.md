# Tasks: MG-470 Timeline task events

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/timeline-events.md
**Tests**: required (test-first); red log in `.autonomy/evidence/MG-470/red-phase.log` before implementation.

## Phase 1: Setup

- [X] T001 [P] Research notes and source S844 (reused S510) in `docs/round3/research/mg-470-timeline-task-events.md`, `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`
- [X] T002 Register `core.agentviz_timeline_events` in `tests/agentviz.cmake`

## Phase 2: Foundational

- [X] T003 Header `include/midigenesis/orchestration/task_timeline_events.h` per contracts/timeline-events.md with a stub `src/orchestration/task_timeline_events.cpp` so the tests compile and fail

## Phase 3: User Story 1 - events on the arrangement axis (P1)

- [X] T004 [US1] Core check `tests/core_standalone/agentviz_timeline_events_check.cpp`: two sections x Bass/Drums; bass@s02 scoped to Bass with a stored candidate; rhythm@s01 scoped to a track the song lacks; one event per task + one marker; lanes by role; marker region = task region; rects start/end at the region's bar pixels; markers >= 24 px; zero writes (FR-001..FR-003, FR-005, SC-003)
- [X] T005 [US1] Implement `buildTaskTimeline`, `taskTimelineFor`, `taskEventRects`, `TaskTimelineEvent::label`, `TaskTimeline::details/text` in `src/orchestration/task_timeline_events.cpp`

## Phase 4: User Story 2 - click selects exact region and shows details (P1)

- [X] T006 [US2] Extend the check: every-pixel hit oracle (last containing rect) equals `hitTaskEvent`; marker on top of its bar; `taskEventScope` bars = region and tracks = scope ids; whole song covers every lane; unknown track refused with `orch.timeline.tracks` (FR-003, FR-004, SC-001, SC-002)
- [X] T007 [US2] Implement `hitTaskEvent`, `taskEventScope` in `src/orchestration/task_timeline_events.cpp`

## Phase 5: User Story 3 - keyboard and widget (P2)

- [X] T008 [US3] GUI test `tests/gui/test_task_event_strip.cpp` (SQLite workspace + ArrangementTimelineView + SharedSelection): event count; clicking a bar's centre and a marker sets the shared selection range to the stored region (bars, tracks) and fills the details; Right/Enter selects the next event; unknown-track event leaves the selection unchanged with the reason; accessible description; no writes (FR-004, FR-006, FR-007, SC-004)
- [X] T009 [US3] Implement `src/gui/task_event_strip.{h,cpp}`

## Phase 6: Polish and verification

- [X] T010 Release build, targeted ctest (`agentviz|task_event_strip|timeline`), core-only Release build and test; logs in `.autonomy/evidence/MG-470/`
- [X] T011 [P] `python -I scripts/research_check.py`; `ctest --preset windows-msvc-release -R "^(governance|docs)\."`

Optional real validation: none.

## Dependencies

T002, T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010. T001, T011 independent. MVP: US1 + US2.
