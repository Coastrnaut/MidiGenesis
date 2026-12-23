# Analysis: MG-1628

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | tasks T004 (import case "if the helper exists") | The import path was not named | T004 names `ws::reimportMidi` (midi_reimport.h:36) |
| C1 | Coverage | MEDIUM | spec SC-003 / Scenario 3 vs T004 | The open-record case had no assertion | T004 adds a damaged-version history (as lineage() 198-207) naming only readable roles |

Coverage: FR-001 T002-T004; FR-002 T003, T004; FR-003 T004 (open record); FR-004 T003 (existing checks kept, lineage.roles
added) and the area regex (backlog.mg_3048 tests). SC-001..SC-003 T004. Metrics: 4 requirements, 3 success criteria,
8 tasks, coverage 100%, 0 critical, 0 high, 2 medium (fixed), 0 low.
Constitution: Qt-free; offline; no provider calls (ProviderRef in tests is a label); no spend or metric rows; nothing stored.
Song kinds: workspace songs.
Already on main: role per step via MG-3048 (src/workspace/phrase_lineage.cpp:81; tests backlog.mg_3048.ac01_phrase_lineage,
tests/cli/studio/reports/reports.cmake:27). New: the role summary, its check and the AC test.
