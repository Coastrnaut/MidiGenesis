# Analysis: MG-1620

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| E1 | Coverage | MEDIUM | spec FR-004 vs tasks | FR-004 (studio shows the message) is covered only by split T005; no success criterion named it | SC-004 added, owned by the studio window slot |
| I1 | Inconsistency | LOW | spec SC-003 vs tasks planted faults | SC-003 named 2 faults; tasks plant 4 | SC-003 lists all 4 |

Coverage: FR-001 T002-T003 (a, b); FR-002 T003 (unchanged head, history, events; V1 kept); FR-003 T003 (c); FR-004 T005 (split); FR-005 no
stored field (T002 adds a function only). SC-001..SC-003 T003, T006; SC-004 T005.
Metrics: 5 requirements, 4 success criteria, 7 tasks, coverage 100% (FR-004 by a split), 0 critical, 0 high, 1 medium and 1 low (both fixed).
Constitution: one workspace service, a refusal writes nothing; Qt-free core part; offline, no provider or spend; no metric rows; the GUI part is
a studio window split. Song kinds: workspace songs (service path, tested here); untitled and classic songs (studio settings path, split only).
Already on main: both refusals exist (src/shell/view_session.cpp:22, 49; src/workspace/service.cpp:404) and core.shell_view_session tests
the limits one by one; no test proves the song is still saved after a refusal and the studio's hidden-track path is silent.
