# Research: MG-1025

## R1. Where the writer lives
- **Decision**: mg_platform (`core/platform.h`, implemented in the existing platform files).
- **Rationale**: the seam already holds every OS difference (platform.h:2-8) and is linked by mg_ledger alone
  (tools/ledger/CMakeLists.txt:38), so mg_ledger can switch later (S2). No new source file, no S6 edit.
- **Alternatives**: keep it in mg_core (mg_ledger cannot use it); a new mg_util library (new target).

## R2. Durability
- **Decision**: always flush (planning note §9 Q2): Windows writes through a `CreateFileW` handle and calls
  `FlushFileBuffers` before closing, then `MoveFileExW(REPLACE_EXISTING | WRITE_THROUGH)`; POSIX `fsync(fd)`, `rename`,
  then `open(dir, O_RDONLY)` + `fsync`. Pattern exists at src/workspace_qt/project_lock.cpp:166 and :207.
- **Rationale**: R8F08-AC02 asks for intact replacement after failure; the fixed `.tmp` without flush can leave an
  empty target after a power loss on some file systems.

## R3. Temporary name
- **Decision**: `.<target name>.<pid>-<counter>.tmp`, counter atomic per process. Facts: only project.cpp:109 and
  smf.cpp:755 use `<target>.tmp`; candidate_export.cpp:39 already uses a hidden random-suffix pattern. No code reads or
  cleans `<target>.tmp` (grep of src for `.tmp"`), so the name change has no reader.

## R4. Keeping exact codes and messages in forwards
- **Decision**: the shared routines return the code; each forward maps code -> its own existing message text
  (project.cpp messages: "cannot create temporary file for '<p>'", "write failed; original preserved", "cannot create
  backup; original preserved", "atomic replace failed: <ec>"; smf.cpp messages: "cannot write temporary file for
  '<p>'", "write failed for '<p>'", "atomic rename failed for '<p>'"). The `<ec>` text of project.cpp's rename message
  comes from the shared result's system message field.
- **Rationale**: FR-005/FR-011; existing tests may match messages.

## R5. Fault switch
- **Decision**: `SaveOptions::failAt` (enum SaveStep {None, Create, Write, Flush, Backup, Replace}) and
  `SaveOptions::pauseBeforeReplace` (blocks until killed; used only by the kill test child). Defaults None/false.
- **Rationale**: reachable only by a caller option (clarification 3); mirrors src/workspace/disk_fault.cpp's explicit
  test hook style.

## R6. Callers kept, with reason
| Copy | Reason kept |
|---|---|
| src/platform/platform.cpp:29/36 writeBytes/readBytes | internal to platform temp helpers; callers treat ""/false as "absent" |
| src/cli_ws/ws_cli.cpp:390 | always case-insensitive by documented CLI rule |
| src/mcp/workspace.cpp:24 | no canonicalization by design (MCP project ids, no file-system resolution) |
| src/cli/studio_theory_fixtures.cpp:61 | different rule (to be reviewed with MG-1022, S9/WIN) |
| src/workspace/disk_fault.cpp:72 | no `absolute` step; recovery semantics, reviewed later |
| src/analysis/corpus.cpp:647 | strict proper ancestor (folder itself is outside) |
| src/orchestration/candidate_export.cpp:45 | hard link, never overwrites |
| src/ai/key_ring.cpp:334 | credential store write (DPAPI); security review needed before a move |
| src/cli_ws/ws_cli.cpp:1355 | folder swap, not a file replace |
| tools/evidence/files.cpp:54, tools/ledger/*.cpp, tools/repo_check/checks/lab_bin.cpp:365 | RC1 / S2 / later repo_check feature |

## R7. Kill test
- **Decision**: the test re-invokes `mg_core_tests util_file_io_check kill_child <dir>` through `mgh::run` with a
  timeout; the child saves with `pauseBeforeReplace` after writing a marker file; the parent waits for the marker
  (bounded 30 s), the harness timeout kills the child tree, the parent checks the target hash and then saves again.
- **Rationale**: real process death, as the master plan requires for crash windows (no in-process substitute).

## R8. Race test
- **Decision**: two threads in one process, 20 rounds, each saving a distinct 64 KiB content to the same target;
  after each round the target equals one of the two contents and the folder has no `.tmp` of either.
