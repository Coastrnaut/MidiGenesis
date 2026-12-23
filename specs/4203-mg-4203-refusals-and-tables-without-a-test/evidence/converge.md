# MG-4203: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the test passes is in C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md. No product code changed.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | the rule of locks of the song service (`checkLockRule`) | `tests/core_standalone/change_walk_check.cpp:104` (int lockedPart): "alters locked material" with a proposal that keeps the lock, "lock_change" with one that would take it away | met |
| FR-002 | `src/orchestration/result_ingestion.cpp:135` (is.add("ingest.lock") | `lockedPart`: `review.walk.revalidate` and `ingest.lock` in the message | met |
| FR-003 | `src/workspace/service.cpp:753` (return R::fail("ws.service.read_only", "workspace is open read-only");) | `tests/core_standalone/change_walk_check.cpp:150` (int readOnlySong): all and some accepted | met |
| FR-004 | the version check before the locks | `lockedPart`: `ws.service.stale`, all and some accepted | met |
| FR-005 | none, it is about the table | read: the note, the two rows and `tools/repo_check/checks/dispositions.cpp:3` (MG-4203) | met |
| FR-006 | none | read: C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/dispositions-comparison.md | met |
| US1 scenarios 1 to 3 | as FR-001, FR-002, FR-004 | `lockedPart` | met |
| US1 scenarios 4, 5 | as FR-003 | `readOnlySong`: refused, then applied after the song can be written again | met |
| SC-001 | as above | `tests/core_standalone/change_walk_check.cpp:88` (int refused): number of stored events and version before and after | met |
| SC-002 | none, it is about the tests | planted faults 4203a to 4203c in C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md | met when that results.md shows it |
| SC-003 | as FR-005 | read in the table | met |
| SC-004 | as FR-006 | 452 rows = 270 with a test + 182 without; 283 tests = 270 + 13 | met |
| AC-1 | as FR-001 to FR-003 | as SC-001, SC-002 | met when that results.md shows it |
| AC-2 | the second half of the choice: the check was retired on purpose without a successor | as FR-005 | met |
| AC-3 | as FR-006 | listed; no row was removed or changed because of the comparison. Correcting the 182 rows is not done here: no check reads them | met, as the spec limits it |
