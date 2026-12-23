# Analysis: MG-2422 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| E1 | Coverage | MEDIUM | spec.md FR-007, FR-009; tasks.md T007 | No Qt-free task covered "contacts nothing, no consent" or the start-screen-off alternate start; both were left to the GUI split | Fixed: T007 asserts no step uses the AI start or a provider action, and the 7-step journey without the start screen passes |
| I1 | Inconsistency | LOW | research.md R5 | The action count included an Escape that no journey step has | Fixed: count is 13 (<= 16) |
| U1 | Underspecification | LOW | tasks.md T004 | The start screen control name was assumed | Checked: `startComposeOffline` is the real objectName (src/gui/start_screen.cpp:99) |

Coverage: FR-001 T004; FR-002 T003/T005/T009; FR-003 T005/T009; FR-004 T005/T009; FR-005 T005/T009; FR-006 T006/T007;
FR-007 T007 (catalogue level; live counters in the GUI split); FR-008 T008/T009; FR-009 T007. 9/9 FRs covered, 12 tasks,
0 unmapped. SC-001..SC-004 map to T007/T009.

Constitution: Qt-free core; no network, no stored field, no CLI/MCP name; no human listening claimed. 0 critical, 0 high.
The live window walk is a proposed split (`backlog.r8_149.ac01_window`, studio window slot). Ready for implement.
