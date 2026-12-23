# Converge: MG-4426 (tests and the gate clean up their temporary folders)

Assessed 2026-12-23. "Not run" means: the test is written, but the C++ part has not been compiled yet. Logs of the gate
part: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4425-4426/.

Tests: A = tests/governance/temp_root_test.cmake (core.test_temp_root), B = tests/r6/gate_workflow/temp_test.cmake
(governance.r6_gate_temp), C = governance.temp_leak_extended.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 own folder for each run | tests/support/mg_test_runner_main.cpp (main), mg_temp_root.h `RunTemp` | A part 1 | not run |
| FR-002 gone at the end, any result | mg_temp_root.h `~RunTemp` | A part 1 (`leave`, `exit`, read-only file) | not run |
| FR-003 own left-overs go | mg_temp_root.h `sweep` | A part 4 "killed" | not run |
| FR-004 in use stays | mg_temp_root.h `RunNote::openAlone` | A parts 5, 6, 7 | not run |
| FR-005 only name and note of this program | mg_temp_root.h `sweep`, `removeLeftOver` | A part 4 "no note", "other program", "other name", "similar name", "protected" | not run |
| FR-006 a child uses the folder | mg_temp_root.h `RunTemp` (`join`) | A part 6 | not run |
| FR-007 MG_KEEP_TEMP=1 | mg_temp_root.h, mg_temp_dir.h `keepTemp` | A part 2 | not run |
| FR-008 no folder: runs as before | mg_temp_root.h `RunTemp` | A part 3 | not run |
| FR-009 Qt folder in the user's data | tests/support/mg_test_main.h `removeUserData` | A part 8 | not run |
| FR-010 gate folder for the test steps | cmake/gate.cmake `_gate_temp_open`, `_gate_step_command` | B "pass", "workflow" | pass |
| FR-011 gone after a pass, kept after a failure | cmake/gate.cmake `_gate_temp_close` | B "pass", "failure" | pass |
| FR-012 folders of ended gates go | cmake/gate.cmake `_gate_temp_sweep` | B "free", "held", "just used", "no note", "similar name" | pass |
| FR-013 24 hour rule leaves work folders and protected names | cmake/gate.cmake `_gate_prune_temp`, `_gate_protected_below`, `_gate_remove_around` | B "24 hours", "protected" | pass |
| FR-014 switches | cmake/gate.cmake `_gate_prune_off` | B "switches" | pass |
| FR-015 old side of E04, E50, E56, E58 | tests/r6/e04/test_e04_entry.py:206, e50:140, e56:163, e58:160 | C; the function alone was run with stand-ins | stand-ins pass, C not run |
| FR-016 guide | docs/guides/build.md, "Tests under load" | by reading | met |
| SC-001, SC-002 nothing left | as FR-002, FR-003 | A parts 1, 4 | not run |
| SC-003 a planted folder per rule | A, B | table below | gate part pass |
| SC-004 a passed gate leaves nothing | as FR-011 | B "pass" | pass |
| SC-005 no single test changed | only the shared start routine and the four Python tests | by the list of changed files | met |

## Rules taken out, one at a time (gate part)

Each time test B failed in the cases named here.

| Rule taken out | Case that failed |
|---|---|
| a held folder stays | held: the folder of a gate that runs stays |
| used less than an hour ago stays | just used |
| no note: stays | no note |
| only names of the exact form | similar name |
| protected names are looked for inside a folder that goes | protected; 24 hours: a protected name below an old entry |
| protected entries are left out of the removal | protected; 24 hours: a protected name below an old entry |
| the 24 hour rule skips protected names | 24 hours: an entry with a protected name |
| the 24 hour rule skips gate folders | no note |
| the 24 hour rule skips work folders of Git | 24 hours: a work folder of Git |
| the switches | switches: ... remove nothing |
| MG_KEEP_TEMP=1 keeps the own folder | switches: MG_KEEP_TEMP=1 keeps the folder of a passed gate |
| kept after a failure | failure: the folder stays |
| test steps only | pass: another step keeps the shared folder |
| names with `;` and `[` are handled | free (odd names included); protected: the rest around it goes |
| the gate holds its folder | pass: the gate holds the folder while the step runs |
| a workflow step knows the folder | workflow: the step uses it; the last step removes it |

The same for the rules in mg_temp_root.h needs a build (T015).
