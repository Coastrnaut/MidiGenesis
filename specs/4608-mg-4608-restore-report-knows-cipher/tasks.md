# Tasks: Restore's report knows the transcript cipher (MG-4608)

**Tests**: required (FR-006, SC-001..SC-003), written first and seen red. Boxes ticked only from the implementer's own logs, by hand.

## Phase 1: Setup

- [ ] T001 Find the registered test that runs `midigenesis_ws restore` on a fixture archive (search the tests folders for "restore" with the ws command) and note its name in tasks.md; if none, the new test goes beside tests/core_standalone/workspace_restore_check.cpp
  Answer (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, list E, read at cd0451833d; box left open for a re-read): The registered test is `backlog.mg_4608.restore_counts_protected`; the counting itself is in `backlog.r8_262.ac01`.

## Phase 2: Foundational

- [x] T002 Build a test archive fixture in the test itself (no committed binary): one workspace with two audit rows, one transcript kept with this platform's cipher and one with a stand-in scheme, then a portable archive with transcripts included (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4608-plants-run-2026-12-24/)

## Phase 3: User Story 1 - The command line counts only truly protected transcripts (P1)

**Independent Test**: run the restore command on the T002 archive and read its text and JSON.

- [x] T003 [P] [US1] Write the restore test (both sources: a backup folder and an .mgarchive file, each `--into NEWDIR`) that expects "protected, cannot be opened here: 1" on Windows and 2 where the platform cipher is unavailable, and the same counts in JSON `archive_open_report`; see it red (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4608-plants-run-2026-12-24/)
- [x] T004 [P] [US1] Write the no-text test: the command's stdout, stderr and the restored folder hold no plain text of either transcript (FR-004); see it pass before and after (guard) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4608-plants-run-2026-12-24/)
- [ ] T005 [P] [US1] Extend tests/core_standalone/archive_open_report_check.cpp with three transcripts of the test cipher's own scheme that must count as protected: a hash mismatch (Edge Cases), one whose decrypt fails, and one that decrypts to bytes without the `MGTX1` header (Words, "openable here") (opened again 2026-12-31, reads-low-11.md part 2, sha256 2b9ae9f29b: the box was ticked without the hash-mismatch case, which research had asked for on 2026-12-25. The case is written now, not built or run; planted fault: the comparison of the hash left out. For the other two cases the earlier tick named C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4608-plants-run-2026-12-24/)
- [x] T006 [US1] In src/cli_ws/ws_cli.cpp:973 create `qt::makePlatformTranscriptCipher()` once and pass it to buildArchiveOpenReport; include midigenesis/qt/transcript_cipher.h (FR-001, FR-003) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4608-plants-run-2026-12-24/)
- [ ] T007 [US1] Keep the read-only rule: a damaged record (a failed store read) leaves the report out and never changes the exit code (FR-005). One damaged record leaves out the whole report, and the person sees only the error code. A cipher failure doesn't leave it out: that transcript counts as protected (T005); cover it in T003 with a damaged store case (written 2026-12-31 on feat/low-hanging-4, not built: damagedRecordLeavesOnlyTheReportOut in tests/cli/ws_provider/test_mg4608_restore_cipher.cpp; its red proof is the exit-code plant of T012)

## Phase 4: Polish

- [x] T008 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4608-no-cipher.patch (drop the cipher argument); on Windows only the T003 test turns red. This plant is Windows-only: on Linux and macOS the platform cipher is unavailable, so T003 expects 2 with or without the fix and stays green (spec SC-003). Keep the CTest log beside it (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4608-plants-run-2026-12-24/)
- [ ] T012 Write and run the other plants beside T008, each with its CTest log, red on every platform: planted-4608-skip-decrypt.patch (a same-scheme transcript counted readable without decrypting; T005 red), planted-4608-skip-magic.patch (the `MGTX1` check left out; T005 red), planted-4608-print-text.patch (the report prints decrypted text; T004 red), planted-4608-exit-code.patch (a report failure changes the exit code; the T007 damaged-store row of T003 red); never in the repository
- [x] T009 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/cli/README.md:3656 names no counts, so it says nothing wrong; converge.md records it) Check the `restore` row of docs/cli/README.md (:3437) names the counts as they now are; change it in the same commit if it says otherwise
- [x] T010 Run the feature tests and the CLI suite through the test token (`ctest --preset agent-ninja-release -R "archive_open_report|restore" -j 8`); tick from that log only (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4608-plants-run-2026-12-24/)
- [x] T011 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: converge.md) Converge table (FR/SC to `midigenesis_ws restore`, file:line, registered test) for the outside converge

## Dependencies

T001-T002 before T003; tests before T006; T008-T012 last.

## Parallel examples

T003, T004 and T005 are separate tests.

## Implementation strategy

One small commit: the call-site change with its tests.
