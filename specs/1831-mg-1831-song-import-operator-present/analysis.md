# Analysis: MG-1831

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | spec Clarifications vs plan Design 2 | The clarification put the missing-path check after the minimum-free-space check; the plan puts it after the seed check (line 1002), before it | Clarification now says after the argument-count and seed checks, before the format and the later checks |
| U1 | Underspecification | MEDIUM | tasks T003 | A compile-step error may have no line, so a strict `line:column` match could fail for the wrong reason | T003 accepts the plan-path form when the diagnostic has no location, as the Edge Cases say |
| C1 | Coverage | LOW | plan | Studio commands answer a missing file with `ws.import.read`; not stated they stay so | Plan names r6_studio_analyze_seeds.cmake:119 and keeps the check in `cmdImport` only |

Coverage: FR-001 T002-T004; FR-002 T003 (exit 5), area regex; FR-003 T005-T007; FR-003a T003 (control character); FR-004 area regex and
product preset; SC-001 T003; SC-002 T006; SC-003 T009.
Metrics: 5 requirements, 3 success criteria, 10 tasks, coverage 100%, 0 critical, 0 high, 2 medium, 1 low (all fixed).
Constitution: no commit on refusal; the reader change in src/workspace uses src/mgl only (Qt-free); no stored field; offline, no provider or
spend; no metric rows. No issues.
