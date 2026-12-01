# Contract: timeline task events (MG-470)

Header `include/midigenesis/orchestration/task_timeline_events.h` (mg_core).

| Function | Contract |
|---|---|
| `buildTaskTimeline(cards, songBars)` | pure; events per data-model.md |
| `taskTimelineFor(service, session, branch)` | head snapshot, `tl::Timeline::build`, `roleTaskCardsFor`; read-only |
| `taskEventRects(t, timeline, canvasVp, xOffset)` | x0 = xOffset + canvasVp.xOfTick(barToTick(from-1)); task w = x(barToTick(to)) - x0 (>= 1); marker w = 24; y = lane * 24 + 2; h = 20 |
| `hitTaskEvent(rects, x, y)` | last rect containing (x, y) (markers on top); nullopt otherwise |
| `taskEventScope(e, timeline, song)` | `tl::selectBars(from-1, to, ids of scope tracks by name)`; `orch.timeline.tracks` when none of the named tracks exists; `timeline.*` errors passed through |

Widget `mg::gui::TaskEventStrip(doc, ArrangementTimelineView*, tl::SharedSelection*)`: `refresh()`,
`setSession(id)`, `eventCount()`, `eventLabel(i)`, `eventRect(i)`, `focusedEvent()`, `activateEvent(i)`,
`detailText()`, `statusText()`, `lastScope()`, `events()`, signal `eventActivated(taskId, kind)`; mouse press,
Left/Right, Enter/Space.
