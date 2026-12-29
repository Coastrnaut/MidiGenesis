# Converge (first look, the builder's own): MG-5322

2026-12-29, branch feat/g17-replay-velocity at 67e6aaa228. By reading only: nothing was built or run on this branch.

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `soundRulesOfSong` and `storedCompile`, src/mgl/replay.cpp | `backlog.mg_5322.ac01_sound_rules_replayed` (the table of marks) | written, not run |
| FR-002 | src/workspace/history_replay.cpp, src/workspace/archive_check.cpp (unchanged, they pass the number on) | the same test; `backlog.mg_5322.ac01_check_archive` | written, not run |
| FR-003 | the same | both tests, with one changed note each | written, not run |
| FR-004 | the same | the first test (versions of rules 1 and 2), and the older tests of MG-2609 and MG-3487 | written, not run |
| FR-005 | src/cli/studio/studio_reproduce.cpp | the first test (`studio reproduce` of the rules-3 version) | written, not run |
| FR-006 | no writer, fixture, golden song or report field in the diff | read in the diff | holds by reading |

Expected on the test commit (before 67e6aaa228): both new tests fail. SC-004 is read from the logs of these two commits.

Open: every box, for a reader or a log (T010 first), and an outside converge. Gaps found: none, so no task was added.
