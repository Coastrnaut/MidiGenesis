# Analysis: MG-1630

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | spec FR-002 "no lock file" vs T002 | Only the database was checked by name; the lock file name was guessed in a fault | T002 checks workspace.sqlite and workspace.lock (project_lock.h:21-22); the fault uses the real name |
| U2 | Underspecification | LOW | research (hidden names are listed) | Asserted, not proven | planted-lock-file also plants a hidden `.probe` file |

Coverage: FR-001..FR-003 T002 (existing script cases) and T003; FR-004 T002, T003. SC-001 and SC-002 T002 (refusals=6,
creates in the missing and empty cases). Metrics: 4 requirements, 2 success criteria, 5 tasks, coverage 100%,
0 critical, 0 high, 1 medium and 1 low (fixed).
Constitution: no product change; offline; no provider or spend; no metric rows. Song kinds: workspace songs.
Already on main: MG-878 (src/cli_ws/ws_cli.cpp:636-648 openExistingForWrite, used by cmdCompose; test
cli.r6_compose_empty_folder, tests/cli/CMakeLists.txt:948). New: the AC's test name and the named file checks.
