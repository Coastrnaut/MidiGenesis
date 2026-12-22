# Analysis: MG-1624

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| I1 | Inconsistency | HIGH | spec Scenario 1 / SC-001 (3, 1, 1) vs tasks T005 (draft with an own version, expected 4) and planted-double-count (5 vs 3) | The test plan did not match the spec's counts | T005 now plants the spec's song first (3, 1, 1; no-dedup count would be 5), then adds a draft version and expects 4 |

Coverage: FR-001 T002-T005, T007; FR-002 T002 (text), T005; FR-003 T005 (one-version song); FR-004 T003 (archive path untouched), T007;
FR-005 T003 (bytes and stdout unchanged), T007 (bytes equal the stored version). SC-001..SC-003 T005, T007, T009. Studio dialogs: T008 split.
Metrics: 5 requirements, 3 success criteria, 10 tasks, coverage 100%, 0 critical, 1 high (fixed), 0 medium, 0 low.
Constitution: read-only open; Qt-free core function; offline; no provider, spend or metric rows; GUI part split to the studio window slot.
Song kinds: workspace songs (a classic .mgproj has nothing left behind).
Not on main: no export reports what stays in the workspace (src/cli_ws/ws_cli.cpp:554-620, src/cli/studio/studio_commands.cpp:62-104).
