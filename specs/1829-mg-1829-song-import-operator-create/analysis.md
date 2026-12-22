# Analysis: MG-1829

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec FR-002, tasks | `--format score` had no test step | T006 imports a `.txt` copy with `--format score` |
| C2 | Coverage | LOW | spec Edge Cases (locks) | Locks in a score JSON had no step | T006 exports and imports a locked track |
| U1 | Underspecification | LOW | tasks planted-other-hash | The id-reassignment plant might not change the hash | Plant now clears the title before `finish` |

Coverage: FR-001 T003-T006; FR-002 T005-T006; FR-003 T008-T010; FR-004 T006 (plan.json), area regex; FR-004a T004, T006; FR-005 T004, T006;
SC-001 T006; SC-002 T010; SC-003 T012.
Metrics: 6 requirements, 3 success criteria, 13 tasks, coverage 100%, 0 critical, 0 high, 1 medium, 2 low (all fixed).
Constitution: commits through the workspace service (`importLegacy`); Qt-free reader in src/workspace; no stored field; offline, no provider or spend;
no metric rows. No issues.
