# Outside converge: MG-4203 (two change-walk refusals get a test; the table no longer names a retired check)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (10)
The refusals are proved by the passed gate test backlog.r8_225.ac01 and the table's note and two rows now say the check was retired. But the change walk has no product entry point yet (MG-4231 is to bring one), so no refusal is reached from a command, MCP tool or window; the table text has no test; and the comparison list the table's note points to is not in the repository.

Entry point: none. `applyChangeWalk` (src/orchestration/change_walk.cpp:180) and `startChangeWalk` (:51) are called only from tests/core_standalone/change_walk_check.cpp; no file under src/cli, src/mcp or src/gui includes include/midigenesis/orchestration/change_walk.h (spec Assumptions: MG-4231). Test: backlog.r8_225.ac01 (tier_gate, Passed), registered tests/core/CMakeLists.txt:2973-2975; the helper `refused` checks code, message text, stored events and head at change_walk_check.cpp:88-99.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 up-to-date walk, all accepted, locked notes or a lock taken away: `ws.service.locked`, nothing written | not reached (tests only): applyChangeWalk change_walk.cpp:180 -> the song service's lock rule | backlog.r8_225.ac01 (tier_gate, Passed): change_walk_check.cpp:139 ("lock_change"), :145 ("alters locked material") | "alters locked material", "lock_change"; checked by r8_225.ac01 :96 | no product caller |
| FR-002 some accepted, a broken lock: `review.walk.revalidate`, the message names the lock check | not reached: change_walk.cpp:197 ("the accepted changes cannot be applied on their own: ..."), src/orchestration/result_ingestion.cpp:135 `ingest.lock` | r8_225.ac01 (Passed): :141 | "...cannot be applied on their own: ... ingest.lock"; checked :96 | no product caller |
| FR-003 read-only song: `ws.service.read_only`, nothing written; a broken lock first | not reached: src/workspace/service.cpp:755-758 | r8_225.ac01 (Passed): :177 (all and some, readOnlySong(bool)), applied again when writable :179-182 | "workspace is open read-only"; checked :177 via :96 | no product caller |
| FR-004 walk older than a lock: `ws.service.stale`, nothing written | not reached: the version check in applyChangeWalk | r8_225.ac01 (Passed): :132-133 | "prepare it again"; checked :96 | no product caller |
| FR-005 the table says the check was retired, when, by which commit, nothing replaced it | doc: tests/governance/dispositions.json:3 (note), :3675-3696 (two rows "Not run since 2026-12-15", "retired on purpose ... cf1b87619f ... nothing replaced it"); tools/repo_check/checks/dispositions.cpp:3 | none: nothing reads the table (by design, the check stays retired) | the note and row texts above; not checked by a test | doc has no test |
| FR-006 the differences are listed by name in the feature's evidence | doc: the note (dispositions.json:3) points to specs/4203-.../evidence/dispositions-comparison.md, which is not in the repository (evidence/ holds only converge.md); tasks.md T008 puts it in MidiGenesis-tmp | none | the note's pointer; not checked | list missing from the evidence; the note names a missing file |
| SC-001 the 5 scenarios give the stated answer; song and stored events unchanged | not reached (as FR-001..FR-004) | r8_225.ac01 (Passed): :97 events and head unchanged; scenario 5 :179-182; lock elsewhere not in the way :153-182 | as above | no product caller |
| SC-002 leaving out the lock check fails scenarios 1 and 2; leaving out read-only fails 4 | none (test property) | planted runs are not in the gate; tasks.md T010 names C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md (not read here) | none | plants not in the gate, no log in the repository |
| SC-003 no sentence or row says the check or its self-test is run | doc: as FR-005 | none | as FR-005 | doc has no test |
| SC-004 the evidence list names every difference; counts add up | doc: as FR-006 | none | none | list missing (as FR-006) |

## Gaps
- FR-001..FR-004, SC-001: the change walk has no product caller; the refusals are proved only through the walk's own functions (T013, after MG-4231).
- FR-005, SC-003: the table's text is right by reading, but no test checks it.
- FR-006, SC-004: the comparison list is not in the feature's evidence, and the table's note names a file that does not exist (T011).
- SC-002: the planted runs are not in the gate and no log is named in the repository (T012).
