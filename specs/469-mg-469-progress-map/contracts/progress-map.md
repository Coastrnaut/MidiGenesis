# Contract: progress map (MG-469)

Header `include/midigenesis/orchestration/progress_map.h` (mg_core).

| Function | Contract |
|---|---|
| `taskProgress(task, session)` | per data-model rules; cancelled -> no status |
| `buildProgressMap(song, session*)` | pure; null session -> every cell not started |
| `progressMapFor(service, session, branch)` | head snapshot + session (one reader); errors `orch.session.*`, `ws.*` |
| `ProgressMap::cellLabel(r, c)` | "<track>, <section> (bars a-b): <symbol> <cell text>; <key> <status> (<reason>); ..." |

Cues added to `vizCue`: not started ◯ (U+25EF, textDisabled), draft ✎ (U+270E, statusDraft, icon draft),
approved ★ (U+2605, statusAccepted, icon accepted), blocked ⛔ is avoided (emoji font) - blocked ⊗ (U+2297,
statusFailed). queued and running reuse the task-state cues.

Panel `mg::gui::ProgressMapPanel`: `refresh()`, `sessionCount()`, `selectSession(i)`, `rowCount()`, `columnCount()`,
`cellText(r, c)`, `cellAccessibleText(r, c)`, `cellColor(r, c)`, `selectCell(r, c)` -> "task:<id>" list,
`detailLines()`, `statusText()`, `map()`.
