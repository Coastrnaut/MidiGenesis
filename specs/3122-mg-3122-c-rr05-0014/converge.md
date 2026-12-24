# Outside converge: MG-3122 (Previous view returns to bar 12's zoom and scroll)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (7)
The product code is there: Previous view restores zoom, row height and both scrolls and does not touch the song. The test this id adds (backlog.rr05_0014.ac01_view_back_bar12) does not exist, so row height, vertical scroll, the bar 12/40 sequence and the planted faults are not proven by any gate test.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | View > Go > Previous view (Alt+Left): src/gui/studio_shell.cpp:1821-1824 (actionViewBack, triggered -> stepView(true)) -> stepView src/gui/studio_shell.cpp:2490 -> restore zoom, rowHeight, scrollX, scrollY :2506-2509 -> restoreUnfoldedViewport :2512 | Only backlog.cap_0570.ac01_back_forward_view_history (tier_gate, Passed); its View compares track, zoom, scrollX only (tests/gui/test_view_history.cpp:76-77, 105); rowHeight and scrollY never compared. The named test is not registered | "Previous view." (studio_shell.cpp:2524), checked by test_view_history.cpp:106 | No test for row height, vertical scroll or the bar 12/40 sequence |
| FR-002 | Same path; stepView changes only the viewport and selection (studio_shell.cpp:2502-2520), no document edit | backlog.cap_0570.ac01_back_forward_view_history (tier_gate, Passed): song JSON and revision unchanged, test_view_history.cpp:116-117; undo history not checked | none beyond the status text | Undo history unchecked; not the named sequence |
| FR-003 | n/a (test property) | none: no planted-fault run recorded, new test missing | n/a | Planted restore never tested |
| FR-004 | CTest entry | backlog.rr05_0014.ac01_view_back_bar12 not in ctest-fc64-names.tsv, no slot barTwelveThenForty in tests/gui/test_view_history.cpp | n/a | Test not written or registered |
| FR-005 | CTest environment QT_QPA_PLATFORM=offscreen (tests/qt/CMakeLists.txt:1056-1057, existing test) | Holds for the existing test only (tier_gate, Passed) | n/a | New test missing |
| SC-001 | as FR-001 | none comparing 4 of 4 values | n/a | rowHeight, scrollY uncompared |
| SC-002 | as FR-002 | backlog.cap_0570.ac01_back_forward_view_history (tier_gate, Passed), test_view_history.cpp:116-117, for its own sequence | n/a | met by the existing test only, not the named one (counted with FR-002) |
| SC-003 | n/a | none | n/a | Planted fault 1 of 1 not shown |

## Gaps
- FR-001: no gate test compares row height and vertical scroll after Previous view.
- FR-002: undo history not checked; the bar 12/40 sequence not run.
- FR-003: planted restore faults never run against a test.
- FR-004: backlog.rr05_0014.ac01_view_back_bar12 not written or registered.
- FR-005: the new offscreen test does not exist.
- SC-001: 4 of 4 values never compared.
- SC-003: planted fault failure never shown.
