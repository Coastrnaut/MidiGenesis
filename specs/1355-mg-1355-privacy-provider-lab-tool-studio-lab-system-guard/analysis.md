# Specification Analysis Report: MG-1355

| ID | Category | Severity | Location(s) | Summary | Recommendation / fix |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | research R5, tasks T006 | `song.propose` takes a whole score text, not a change `kind`; how the kind-based classes (unknown_kind, bad_change_text, plan_lines_removed) look on the MCP route was not stated, so two builders could generate different MCP cases. | Fixed: R5 and T006 give the MCP mapping (unknown_kind: score JSON missing a required member; bad_change_text: score text that is not JSON; plan_lines_removed: score with one unlocked track's notes removed; locked_track: score with a locked-track note changed). |
| U2 | Underspecification | MEDIUM | spec FR-002, data-model | A valid control argument that the independent checker judges invalid would be a generator bug, but it would count as a bypass or a failed control without saying why. | Fixed: FR-002 and T007 require every control argument to be oracle-valid; otherwise the run stops with exit 1 `studio.lab.propose_fuzz.generator`. |
| I1 | Inconsistency | LOW | plan "New names", ledger artifact | The ledger names the artifact "lab tool (studio lab)" while the code it extends is the toolsafety family (MG-692..700). | Kept as `studio lab propose-fuzz` (follows the ledger); declarations sit in studio_toolsafety.h; recorded in plan.md. No change. |

**Coverage summary**

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T007 |
| FR-002 | T003, T006 |
| FR-003 | T005, T006 |
| FR-004 | T005, T006, T007 |
| FR-005 | T009, T010 |
| FR-006 | T007, T008, T010 |
| FR-007 | T005, T006, T007 |
| FR-008 | T002, T010 |
| FR-009 | T013 |
| SC-001..SC-004 | T008, T010, T011 |

**Constitution alignment**: no conflict (offline, scripted mocks labelled mock, Qt-free core untouched, locks and
approvals asserted, historical goldens unchanged).

**Unmapped tasks**: T001, T004, T012 (setup, registration, polish).

**Metrics**: 9 requirements, 4 success criteria, 13 tasks, coverage 100%, ambiguities 0 after fixes, duplications 0,
critical 0.

Next action: ready for implement by a build agent.
