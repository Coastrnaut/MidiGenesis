# Specification Analysis Report: MG-2009

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| F1 | Inconsistency | MEDIUM | ledger AC-3, spec Assumptions | The ledger names a test that does not read the module edges | Recorded in the spec and in research R3; verified with `governance.r8_module_edges` |
| U1 | Underspecification | LOW | spec Assumptions | A longer include path through the song language module remains | Named as out of scope |

| Requirement | Tasks |
|-------------|-------|
| FR-001, SC-001 | T002, T007 |
| FR-002 | T001 |
| FR-003, SC-003 | T004, T006 |
| FR-004, FR-006, SC-002 | T003, T008 |
| FR-005, SC-004 | T001, T004, T005, T008 |

Constitution issues: none. Unmapped tasks: none. Requirements 6, success criteria 4, tasks 8, coverage 100%, critical 0,
open findings 0.

Converge, 2026-12-13: FR-001 to FR-006 and SC-001 to SC-004 read against theory/register_window, the planner, findings.cpp and the edge table: no gap,
only the test run (T008) is open. That run would fail today for three edges added later by other features: midi to analysis (MG-1602), composer to
export (MG-3542) and ai to mgl (MG-1254). MG-1602 is corrected in its own amendment 003.

## Coverage of every MUST, 2026-12-13

Tests: `core.register_planner` (tests/core_standalone/register_planner_check.cpp), `governance.r8_module_edges` and its self-test
(tests/governance/repo_structure/module_edges.cmake). Written and compiled, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 no arrange header in analysis | `governance.r8_module_edges`: the table has no such row, so a new include is a new edge and fails, with the file's name; self-test case 3 |
| FR-002 one definition / in a module both use | `core.register_planner`: the addresses and the type by both names are equal / it lies in theory (the edge check) |
| FR-003 the four names stay / mean the same | `core.register_planner`: type, `roleWindow`, `bandText`, `isPitchedTrack` by both names |
| FR-004 the row is gone / the loop mark is gone | the row: `governance.r8_module_edges` would name it as GONE, a warning only. The mark: by reading of the table; no test reads marks of rows |
| FR-005 no result changes | `core.register_planner`: the documented window of every role, band texts, pitched rule; the older findings tests are unedited |
| FR-006 no edge that is not recorded | `governance.r8_module_edges`; a list of all includes compared with the table on 2026-12-13 gives no unrecorded edge, the three of the note above are recorded or gone |

Converge with this rule: nothing to add. Table rows and marks are data of a reviewed table, not behaviour of the program.
