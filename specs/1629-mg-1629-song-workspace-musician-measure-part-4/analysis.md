# Analysis: MG-1629

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec Edge Cases (compact) vs T005 | The compact form had no assertion | T005 (g) |
| C2 | Coverage | MEDIUM | spec FR-005 (manifest unchanged) vs T005 | No assertion on the written manifest | T005 (f) asserts no `archive_estimate` key |
| I1 | Inconsistency | LOW | tasks planted-drafts-counted vs T005 (c) | Fault said "exceeds the bound", the test checks the part | Fault text aligned |
| U1 | Underspecification | LOW | T005 (c) | How a local-only draft is made was not named | `WorkspaceService::checkpoint` (service.h:316) |

Coverage: FR-001 T004, T005 (f); FR-002 T002, T003, T005 (b); FR-003 T002, T005 (b); FR-004 T003, T005 (c)(d);
FR-005 T004, T005 (f). SC-001 T005 (a)(b)(f); SC-002 T005 (b); SC-003 T005 (f). Metrics: 5 requirements, 3 success
criteria, 10 tasks, coverage 100%, 0 critical, 0 high, 2 medium and 2 low (all fixed).
Constitution: estimate in Qt-free mg_core (only the test links the SQLite store); offline; no provider calls, spend or
metric rows; transcripts not read; nothing stored. Song kinds: workspace songs.
Risk: the records allowance is calibrated (T008); a miss on a fixture recalibrates the documented constant, not the bound.
Not on main: no estimate exists (the dry run gives no size; MG-3813 storage use measures the history, not an archive).
