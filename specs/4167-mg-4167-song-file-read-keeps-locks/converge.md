# Outside converge: MG-4167

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (6)

Product chains (all reach the changed open in src/workspace_qt/sqlite_store.cpp):
- "W+R" studio, same program: the song's writer connection (src/gui/document.cpp:967) and the read-only opener for
  background readers (document.cpp:975-980, `o.readOnly = true`) -> SqliteWorkspaceStore::open (sqlite_store.cpp:2027)
  -> normal open first, then `walWithoutSidecars` (:2044, :2051, :2058) -> sidecarByName (:1973) ->
  songOpenInThisProcess (:1964, :1991) -> header read last. Open-songs list: openImpl registers (:2104-2105),
  close removes (:1961, :2356).
- "R" CLI: `midigenesis_ws` read-only commands -> openReadOnly (src/cli_ws/ws_cli.cpp:249-258); studio host
  openReadOnlyStore (src/cli_ws/studio_host.cpp:80-84); MCP read-only open (src/cli_ws/mcp_main.cpp:201).
- "C" close compaction: SqliteWorkspaceStore::closeCompacted (:2310) -> BEGIN EXCLUSIVE (:2345) -> -shm removal (:2346-).

Gate tests (join-r1-product.log, 8d6b3e0d23, Windows): backlog.mg4167.ac01, ac01_save, ac02, ac03,
backlog.r8_511.ac01/ac02, workspace.mg2784_fallback_guard, test_fault_disk_access: tier_gate, Passed.
BUT ac01 and ac01_save print "OK skipped" on Windows (tests/workspace_qt/mg4167_song_locks.cpp:129-131, :209) and pass
the PASS_REGULAR_EXPRESSION "...: OK" (tests/qt/CMakeLists.txt:245): in the gate they check nothing.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 names first, header last | W+R, R | backlog.mg4167.ac02 (order and list on every system); tier_gate; Passed | n/a | no |
| FR-002 no plain handle while open here | W+R (songOpenInThisProcess :1991) | backlog.mg4167.ac02 (list counts, relative path, two stores); tier_gate; Passed | n/a | no |
| FR-003 writer's lock still held | W+R | backlog.mg4167.ac01; tier_gate; "Passed" = OK skipped on Windows (:129-131) | n/a | yes: not checked in the gate (POSIX only; linux-ci 51207429860 at branch 53de31f0e0 per plan.md Results, not 8d6b3e0d23) |
| FR-004 Linux helper files kept, next save kept (lost-work) | W+R, then another program's close | backlog.mg4167.ac01_save; tier_gate; "Passed" = OK skipped on Windows (:209) | n/a | yes: not checked in the gate (as FR-003) |
| FR-005 MG-2784 fallback still works | R (fallback :2044-2058) | workspace.mg2784_fallback_guard, backlog.r8_511.ac01/ac02, backlog.mg4167.ac02; tier_gate; Passed | n/a | no |
| FR-006 close compaction removes -shm under the exclusive lock | C (:2345-2346) | backlog.mg4167.ac03 (second connection's write refused inside the hook); tier_gate; Passed | n/a | no |
| FR-007 Inventory + source check | n/a (source check) | backlog.mg4167.ac03 (header magic only in sqlite_store.cpp and backup.cpp); tier_gate; Passed | n/a | no |
| FR-008 made-up songs, real programs, planted order red on Linux | n/a (test design) | backlog.mg4167.ac01 (song_lock_probe as a second program); planted case runs only on POSIX | n/a | yes: planted check not in the gate; macOS run still open (tasks.md T013) |
| FR-009 test_fault_disk_access on 3 systems | n/a | test_fault_disk_access; tier_gate; Passed (Windows); Linux per plan.md Results; macOS not recorded (T013) | n/a | yes: macOS evidence missing (T013 open) |
| FR-010 no Windows output changes | W+R, R | test_fault_disk_access, workspace.mg2784_fallback_guard, backlog.r8_511.*; tier_gate; Passed | n/a | no |
| SC-001 lock found held by another program | W+R | backlog.mg4167.ac01 (skipped on Windows) | n/a | yes (as FR-003) |
| SC-002 Linux 2 of 2 helper files, third program reads the save | as FR-004 | backlog.mg4167.ac01_save (skipped on Windows) | n/a | yes (as FR-004; counted with FR-004) |
| SC-003 planted order fails on Linux | n/a | ac01 planted branch, POSIX only | n/a | counted with FR-008 |
| SC-004 MG-2784 checks pass unchanged (3 of 3) | as FR-005 | workspace.mg2784_fallback_guard, backlog.r8_511.ac01, ac02; tier_gate; Passed | n/a | no |
| SC-005 test_fault_disk_access 3 systems | as FR-009 | as FR-009 | n/a | counted with FR-009 |
| SC-006 Inventory complete, 0 unlisted reads | n/a | backlog.mg4167.ac03; tier_gate; Passed | n/a | no |

## Gaps
Counted: FR-003, FR-004, FR-008, FR-009, SC-001, SC-002 (6). The product code is reached on every route; the gaps are
that the lock/lost-save proofs are POSIX-only and the Windows gate runs them as "OK skipped". The Linux evidence is a
branch CI run at 53de31f0e0; a linux-ci and macos-ci run at or after 8d6b3e0d23 that names backlog.mg4167.ac01 and
ac01_save as run (not skipped) closes them. This is task T013 (open); no new task appended (it would duplicate T013).
