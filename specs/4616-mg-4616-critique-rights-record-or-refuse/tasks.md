# Tasks: Studio critique keeps its send-rights record or refuses (MG-4616)

**Tests**: required (FR-006, SC-001..SC-003), written first and seen red. Loopback stand-in and scratch consent store only. Boxes
ticked by hand from the implementer's own logs.

## Phase 1: Setup

- [ ] T001 Read how `studio critique` maps an error code to its exit status (src/cli/studio) and note the status
  `send.rights_record_failed` will get; write it here
  Answer (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, list E, read at cd0451833d; box left open for a re-read): `send.rights_record_failed` has no line of its own in `exitCodeFor` (src/cli/studio/studio_core.cpp:166-291), so it ends with 3, a file error.
  Read again on main 551da37395: still so; the last line, `return kExitIo` (studio_core.cpp:289), gives 3 (include/midigenesis/core/exit_codes.h:16).
  This differed from spec.md:38-39 and plan.md:33, which expect the status of this command's other consent refusals, 8. The lead decided on
  2026-12-31 that the code follows the spec: `exitCodeFor` has a line for this code now and gives 8, the list of error codes in
  docs/cli/README.md names it, and case 9 (critique_local_ws_check.cpp) and studio_core_check.cpp ask for the number. Nothing is sent in
  this case, before and after. No other command returns the code: the MCP host writes it to its log and ends with 2, the window shows it.
  Not built yet.

## Phase 2: User Story 1 - The record is kept before the send (P1)

- [x] T002 [US1] Extend case 9 of tests/cli/studio/critique/critique_local_ws_check.cpp: with `--send-rights-confirmed`, the folder of (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4616-plants-run-2026-12-24/)
  the scratch `MIDIGENESIS_CONSENT_STORE` holds send-rights.jsonl with one new line naming this song (`song_key`) and route
  `local:qwen`. "Before" is measured when the request arrives: a slot on the stand-in's `QTcpServer::newConnection`
  (tests/support/mock_http_server.h:48), run in the test's event loop while the command runs, reads send-rights.jsonl at that moment
  and keeps the line count it saw; the test needs that count to be 1, not only a line after the run. See it red (FR-001, SC-001)
- [x] T003 [US1] Add a case: a directory named send-rights.jsonl in the scratch folder, so the append fails on every platform (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4616-plants-run-2026-12-24/)
  (`create_directories` of the folder still succeeds, send_rights.cpp:149-151; an unwritable folder is not used, since Windows
  permissions and an elevated run make it unreliable), gives `send.rights_record_failed`, zero stand-in requests and connections, and
  no `send_rights` in any result (FR-002, SC-002)
- [x] T004 [US1] Add cases: a dry run writes no line; an own (not imported) song writes no line; two confirmed runs give two lines (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4616-plants-run-2026-12-24/)
  (FR-003, spec Edge Cases)
- [x] T005 [US1] In src/cli/studio/studio_critique.cpp (:221-229), call `ai::sendrights::appendSongRecord( (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4616-plants-run-2026-12-24/)
  ws::resolveConsentStorePath().parent_path(), material, kLocalProvider, at)` before `songRecordLine`/standard error, the grant and the
  critic's material; return its error on failure (FR-001, FR-002, FR-004)

## Phase 3: Polish

- [x] T006 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4616-no-record.patch (the T005 call removed): T002 turns red and no other (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4616-plants-run-2026-12-24/)
  test (SC-003). Also, each with its CTest log beside it: planted-4616-write-after-send.patch (the T005 call moved after the critic's
  send: the line exists after the run, but the T002 count at the request is 0, so T002 red), planted-4616-error-ignored.patch (the
  T005 call's failure ignored; T003 red); never in the repository
- [ ] T007 docs/cli/README.md:3812-3814: apply the proposed sentence only after the owner's yes (FR-005); record which in the converge
  table
- [x] T008 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 4594 and the CLI tests Passed) Run `ctest --preset agent-ninja-release -R "critique_local" -j 8` and the CLI suite through the test token; tick from that
  log only; confirm nothing of MG-1171..1183, MG-4617 or MG-4618 is touched

## Dependencies

T001 first; T002-T004 red before T005; T006 after T005; T007 independent of the code.

## Parallel examples

T002-T004 are cases in one file; T007 any time.

## Implementation strategy

MVP is the whole feature: T002, T003 and T005.
