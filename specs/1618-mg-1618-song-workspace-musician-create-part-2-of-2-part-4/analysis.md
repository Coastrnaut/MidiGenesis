# Analysis: MG-1618

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| C1 | Coverage | LOW | spec FR-003, scenario 3 | The all-rests refusal had no task | T005 names the existing proof (`core.musicxml_import_bad_files`, musicxml_import_check.cpp:209) run by the area regex |
| U1 | Underspecification | LOW | tasks T003 | The new function's place was not given; the file's helpers sit in an anonymous namespace and C++ needs it declared before the dispatch | T003 places it inside the namespace, before line 341 |

Coverage: FR-001 T003(a-d); FR-002 T003(b, c); FR-003 T005 (existing test); FR-004 T004 (`roundTrip()` still runs first, unchanged);
FR-005 (no stored field); SC-001 T003(d); SC-002 T006; SC-003 T006 (area regex).
Metrics: 5 requirements, 3 success criteria, 7 tasks, coverage 100%, 0 critical, 0 high, 0 medium, 2 low (both fixed).
Constitution: test-only change in a Qt-free core check; MG-1603's passed assertions untouched (the new checks are added, the old ones kept);
offline, no provider or spend; no metric rows; no GUI.
