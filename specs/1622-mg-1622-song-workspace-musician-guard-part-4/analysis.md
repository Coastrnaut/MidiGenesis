# Analysis: MG-1622

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | tasks area regex, quickstart | `^(cli|ws_cli|studio)\.` used prefixes that do not exist; the registered prefixes are `cli.` and `mcp.` | Area regex is `^(cli|mcp)\.` |
| U1 | Underspecification | LOW | tasks T006 | "other expectations" was open-ended | T006 names the one file found (holdout paths removed first) and re-checks after the merge |
| C1 | Conflict (ruling) | MEDIUM | spec Assumptions, research.md | Narrows MG-1226 (owner PG-02): agent-session lock clears were recorded, now refused | Kept as the conservative choice; reported as a ruling to confirm |

Coverage: FR-001 T002, T004; FR-002 T002, T004 (message); FR-003 T003, T004 (person, script); FR-004 T004 (unlocked edit); FR-005 T003 (old
author labels still read). SC-001..SC-003 T004, T007.
Metrics: 5 requirements, 3 success criteria, 8 tasks, coverage 100%, 0 critical, 0 high, 2 medium (1 fixed, 1 ruling), 1 low (fixed).
Constitution: one service rule; refusals store nothing; Qt-free; offline; no provider, spend or metric rows; no GUI. Song kinds: workspace songs;
classic .mgproj edits outside the workspace are MG-3928's (slot 8).
Already on main: agents through the tools are refused (src/workspace/service.cpp:610-612, test core.workspace_lock_override_actor); the
agent-session command-line path is the gap.
