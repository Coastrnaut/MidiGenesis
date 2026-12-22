# Analysis: MG-1619

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | spec SC-001, Independent Test vs tasks T006 | Spec counted 4 chorus versions; tasks plant 5 (the opening-key version of FR-003 was missing from the count) | SC-001 and the Independent Test now name 5 versions |
| U1 | Underspecification | MEDIUM | tasks T006 | The song's creating version adds the sections, so it touches the chorus too and would break "exactly" | T006 compares only the versions after the creating version, and says why |

Coverage: FR-001 T002-T003, T006 (version 4, 6); FR-002 T004, T006 (version 1); FR-003 T005, T006 (versions 2-3); FR-004 T008 (MG-387
check); FR-005 (no stored field; derived read model); SC-001 T006; SC-002 T008; SC-003 T008 (4 plants).
Metrics: 5 requirements, 3 success criteria, 9 tasks, coverage 100%, 0 critical, 0 high, 2 medium (fixed), 0 low.
Constitution: one read model of the one workspace service; nothing written; Qt-free; offline, no provider or spend; no metric rows; no GUI
change. Song kinds: workspace songs (classic .mgproj has no history to search).
