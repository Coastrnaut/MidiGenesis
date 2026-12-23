# Analysis: MG-4054 (2026-12-22, slot 5)

Read spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/import-journal.md, the constitution, and for the
fault src/cli_ws/ws_cli.cpp:1035-1038 (`if (!r.ok()) return refuse(c, r.error());` for the journal, also when a primary
source was read), src/workspace/legacy_import.cpp:268-276 (`ws.import.journal` when recoverLatest fails; an unreadable
file fails earlier through readFail), legacy_import.cpp importLegacy (no `recovered-journal` branch when the journal is
empty), src/cli_ws/main.cpp:50 (the program runs mg::wscli::run, which the test calls), and tests/qt/CMakeLists.txt:6-14
(mg_add_qtest registers the whole test_ws_cli, so the new slot also runs inside `test_ws_cli`).

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| U1 | Underspecification | LOW | spec Edge Cases item 1, tasks T003 (c) | that a 0-byte journal gives `ws.import.journal` (and not a read error) is assumed, not read | T001 reads readText and recoverLatest for an empty file and records it; if the empty file gives another code, T003 (c) expects the refusal instead and the spec edge case is corrected before implement |
| C1 | Coverage | LOW | spec US1/3, SC-003 | no task names the existing importProjectAndJournal run | T006's regex runs `test_ws_cli` (all slots, including importProjectAndJournal); stated in the T006 note |

No CRITICAL, HIGH or MEDIUM finding. No constitution conflict (no mg_core change, offline, no silent loss: the empty
journal is named).

## Coverage

| Item | Task(s) | Notes |
|---|---|---|
| FR-001 go on with the project, exit 0, one warning with the file name | T002, T003 (a) (b) (c) | U1 for (c) |
| FR-002 no `recovered-journal` branch, recovered null | T003 (a) (b) | |
| FR-003 journal alone refused, exit 5, no folder | T002 (unchanged path), T003 (d) | |
| FR-004 unreadable journal refused | T002 (other codes unchanged), T003 (e) | |
| FR-005 complete journal unchanged | T006 (test_ws_cli runs importProjectAndJournal) | C1 |
| FR-006 offline, command-line test, planted fault | T003 (g), T004, T006 | |
| SC-001 exit 0, 1 warning, 0 branches, 2 versions | T003 (a) | |
| SC-002 alone: exit 5, folder absent | T003 (d) | |
| SC-003 MG-333 test unchanged | T006 | C1 |
| SC-004 planted fault refused | T003 (g), T006 (product fault) | |
| US1/1, US1/2 | T003 (a), (b) | |
| US1/3 | T006 | C1 |
| US2/1, US2/2 | T003 (d), (e) | |
| Edge: 0-byte journal, files unchanged, warning order | T003 (c), (f), T002 | damaged middle record out of scope |

Metrics: 6 FR, 4 SC, 5 acceptance scenarios; 6 tasks; coverage 100%; 0 critical, 0 high, 2 low. U1 and C1 are folded
into tasks.md in this commit (T001 and T006 wording; no FR or SC change).
