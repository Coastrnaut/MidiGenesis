# Converge: MG-4113 (speckit-converge, 2026-12-23, slot 7, after the slot's targeted runs)

Outcome: converged; tasks.md unchanged (no Convergence phase). Checked 7 FR, 3 SC, 5 acceptance scenarios (US1 AC1-2,
US2 AC1-2, US3 AC1), 6 edge cases, the plan's touch-points and constitution I-VII. Judged by reading the code of
combo/slot7-r2 (fix/recheck-studio-2 for these files); no script. Evidence: the slot's targeted runs of 2026-12-22/23
(backlog.mg4113.ac01_check_does_not_grow, ac02_damaged_older_still_named and ac03_damaged_newest_refused pass, with
test_ws_cli, test_fault_corruption and cli.r6_studio_edit); the planted fault, one plant build of 2026-12-23 in slot 7 (patch C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-all.patch, results and logs in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-run/plants.txt and plants-<switch>.log; the sources were restored afterwards and `git grep MG_PLANT_ -- src include` finds nothing): MG_PLANT_MG4113 fails 3 of 3 backlog.mg4113 tests.

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/cli_ws/studio_host.cpp:172-182 (the write check before every studio command-line write); src/workspace/health.cpp:232-272 `checkWriteScope` (the current version of every branch: its record, envelope and the parts it names) | ac01, ac03 | none |
| FR-002 | health.cpp:239-270 reads per branch head only (no loop over the history) | ac01: 200 versions read at most 1.2 times the objects of 1 version (`objectsRead * 10 <= c1 * 12`) | none |
| FR-003 | every other object a write uses is checked against its fingerprint when it is read or reused (src/workspace/blob_store.cpp:21-23 put of an existing object, :37-38 get; the SQLite store does the same) | by reading; test_fault_corruption passes | none |
| FR-004 | the whole-history report stays at `health` (src/cli_ws/ws_cli.cpp:921-922), backups (src/workspace/backup.cpp:143) and the studio opening (MG-4049, src/gui/document.cpp `checkSongFile`) | ac02: `health` exit validation, problems >= 1, writesAllowed false; MG-4049 ac01/ac02 | none |
| FR-005 | studio_host.cpp:177-181 (refused before anything is stored, with "first problem: <object>") | ac03: `ws.health.corrupt`, the message names the first problem, database hash unchanged | none |
| FR-006 | one rule: whole history at opening (studio, MG-4049), health and backup; the current versions at each command-line write | FR-001, FR-004 | none |
| FR-007 | tests/workspace_qt/test_mg4113_save_check.cpp runs `midigenesis_ws studio edit apply` and `midigenesis_ws health` in process on folders the test makes | the three slots | none |
| SC-001 | as FR-002 | ac01 | none |
| SC-002 | as FR-004 | ac02 | none |
| SC-003 | as FR-005 | ac03 | none |
| US1 AC1-2 | as FR-001/002 | ac01: both writes stored as one new version each | none |
| US2 AC1-2 | as FR-004; a write on the intact newest version is stored | ac02 | none |
| US3 AC1 | as FR-005 | ac03 | none |
| Edge: several branches | health.cpp:238-240 (every branch head) | by reading | none |
| Edge: a write using an older version or a reused object | as FR-003 | by reading | none |
| Edge: the file cannot be opened | studio_host.cpp:165-166 (refused as today) | by reading | none |
| Edge: damaged database pages | the store's damage error on the pages a write reads (remembered by the health guard); the rest found by health, backup or opening | by reading (Clarification 3) | none |
| Edge: `--dry-run` and read commands | they do not take the write hold | test_ws_cli | none |
| Constitution I (Qt-free core), III (refuse before storing) | `checkWriteScope` is in the workspace core | ac03 | none |
| SC planted fault | MG_PLANT_MG4113: `checkWriteScope` also runs the whole-history report and counts every stored object | MG_PLANT_MG4113: ac01_check_does_not_grow, ac02_damaged_older_still_named and ac03_damaged_newest_refused fail | none |


## Round 3 (reader K, C:/GIT/MidiGenesis-tmp/rechecks/round3-read-k.md), at combo/slot7-r2

Results are filled in from the round-3 run (logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/round3/: targeted-clean.log, neighbours-clean.log, plant-<switch>.log, plants.txt). Run 2026-12-23 on combo/slot7-r2 b96424f2be: the 4113 tests passed in targeted-clean.log (79 of 79); FR-003 stays open by reading.

| Point | Met by (code / test) | Evidence | Result |
|---|---|---|---|
| FR-006 on the public page | docs/cli/README.md:4241: studio write commands check the current versions (and what the write uses); health, backup and opening check the whole history | text | done |
| FR-003 (an older version or a reused object used by a write) | still by reading only (sqlite_store get and put check the fingerprint); no test writes from a damaged older version | reader K | open, by reading |
