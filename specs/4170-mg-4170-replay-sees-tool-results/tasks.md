---
description: "Task list for MG-4170: a replay notices a different tool result"
---

# Tasks: A replay notices a different tool result (MG-4170)

**Input**: specs/4170-mg-4170-replay-sees-tool-results/ (spec.md, plan.md, research.md, data-model.md, contracts/request-fingerprint.md, quickstart.md)

**Tests**: required by the spec (SC-001..SC-005, user's way and planted faults). No build or test run now (lead rule of
22 December); the combined build runs the quickstart later.

## Phase 1: Setup

- [X] T001 List every caller of `requestHash(` in src/ and tests/tools/ and confirm each keeps the one-argument (version 1) call except audit.cpp:371 and :425

## Phase 2: Foundational

- [X] T002 In include/midigenesis/ai/audit.h add `kRequestHashVersion = 2`, the overload `std::string requestHash(const StructuredRequest& r, int version)`, the comment that `requestHash(r)` is version 1 and names its other users, `AuditRecord::requestHashVersion` ("Valid values: 1, 2"; default kRequestHashVersion), and `request_hash_version` after `request_hash` in kAuditRecordFields
- [X] T003 In src/ai/consent/audit.cpp implement `requestHash(r, version)`: version 2 adds to a turn object `tool_calls` [{id, input, name}] and `tool_results` [{content, error, for}] only when that turn has them, never content blocks; `requestHash(r)` returns `requestHash(r, 1)`

## Phase 3: User Story 1 - A replay stops when a tool returned something else (P1)

**Goal**: new records fingerprint in version 2 and the replay compares in the record's version.
**Independent Test**: core.mg4170_replay_tool_results.

- [X] T004 [US1] In src/ai/consent/audit.cpp RecordingProvider::send set `rec.requestHashVersion = kRequestHashVersion` and `rec.requestHash = requestHash(req, rec.requestHashVersion)`
- [X] T005 [US1] In src/ai/consent/audit.cpp ReplayProvider::send compare `requestHash(req, rec.requestHashVersion)`; message "the request differs from record <seq> (request hash mismatch, fingerprint version <v>); replay stopped"
- [X] T006 [US1] Create tests/cli/studio/roles/replay_tool_results_check.cpp: record a bass_specialist tool loop (song_read, then "done") through RecordingProvider with the role run's request; `studio role run bass_specialist --provider replay:<audit>` on the unchanged song exits 0 (0 proposals); after a note change it exits 10 with studio.provider.replay_diverged naming fingerprint version 2 and main unchanged (planted fault: version 2 as role and text only)
- [X] T007 [US1] Register `core.mg4170_replay_tool_results` in tests/cli/studio/roles/roles.cmake (mg_test_program in mg_core_tests, links mg_studio_cli mg_core, PASS_REGULAR_EXPRESSION "replay_tool_results_check: OK")
- [X] T008 [P] [US1] Add a core step to tests/core_standalone/provider_ops_check.cpp: version-2 fingerprints differ for a tool result's content, error flag and call id and a tool call's id and input; a replay with a changed tool result is refused with replay.diverged; for a tool request requestHash(r) == requestHash(r, 1) != requestHash(r, 2) (FR-006)

## Phase 4: User Story 2 - Recordings say which fingerprint they carry (P1)

**Goal**: the record field is written, read, defaulted and validated.
**Independent Test**: the AC-2 step of core.provider_ops.

- [X] T009 [US2] In src/ai/consent/audit.cpp auditToJson write `request_hash_version`; auditFromJson read it: absent = 1, "Valid values: 1, 2", anything else fails `audit.format` "audit record <seq> has an unknown request_hash_version"
- [X] T010 [P] [US2] Add a core step to tests/core_standalone/provider_ops_check.cpp: a new record carries 2 in memory and JSON; a record JSON without the field reads 1 and replays a tool request matched in version 1 (planted fault: absent read as 2); 3 and "2" fail audit.format
- [X] T011 [P] [US2] Add `request_hash_version` to the kAuditRecordFields row of docs/guides/privacy-security.md "## Recorded fields" with one sentence on versions 1 and 2

## Phase 5: User Story 3 - Requests without tools behave as today (P2)

**Goal**: tool-free fingerprints and other users unchanged.
**Independent Test**: the AC-3 step of core.provider_ops and the unchanged replay steps.

- [X] T012 [P] [US3] Add a core step to tests/core_standalone/provider_ops_check.cpp: for the tool-free request(), requestHash(r, 2) == requestHash(r, 1) == requestHash(r); the existing replay and divergence steps stay as they are

## Phase 6: The divergence message names its cause (FR-008, lead 22 December)

- [X] T014 [US1] In include/midigenesis/ai/audit.h add `AuditRecord::requestHashV1` and `request_hash_v1` to kAuditRecordFields; in src/ai/consent/audit.cpp write and read it (absent = empty), store `requestHash(req, 1)` in RecordingProvider, and in ReplayProvider::send choose the message by comparing `requestHash(req, 1)` with it
- [X] T017 [US1] In src/mcp/studio/studio_roles.cpp (role run failure, line 320) show the replay's own message after its code, so the person running `studio role run --provider replay:` reads the cause
- [X] T015 [P] [US1] Add `request_hash_v1` to the kAuditRecordFields row of docs/guides/privacy-security.md
- [X] T016 [US1] Assert both messages in tests/core_standalone/provider_ops_check.cpp (tool result only; changed text; legacy record without the field) and the tool-result message in tests/cli/studio/roles/replay_tool_results_check.cpp

## Phase 7: Polish

- [X] T013 Write the converge table (FR, SC, AC to code line and assertion) in the converge commit

## Phase 8: The message after a redacted answer (FR-008, SC-007, reader's finding, 2026-12-23)

- [X] T018 [P] [US1] Add `divergenceAfterRedactionNamesTheRedaction` to tests/unit/test_audit.cpp: three redacted recordings (a path and a name in a tool call, a value under a credential name, a name in the answer text) stop at record 2 with a message that names the redaction and not a new id or revision; the version-1 form of the two tool-call recordings replays to its end; without redaction the message stays (done: test_audit, which holds divergenceAfterRedactionNamesTheRedaction (tests/unit/test_audit.cpp:464), passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [X] T019 [P] [US1] Add step 4 to tests/cli/studio/roles/replay_tool_results_check.cpp: a role session whose tool call held an invented password, replayed with `studio role run --provider replay:` on the unchanged song, exits 10 and says that the recording was redacted; the written file doesn't hold the password (done: core.mg4170_replay_tool_results, which runs replay_tool_results_check.cpp with step 4 (:221), passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [X] T020 [US1] In `ReplayProvider::send` in src/ai/consent/audit.cpp add the clause of contracts/request-fingerprint.md to both messages when an answer served earlier was redacted (done: the message is checked by test_audit and core.mg4170_replay_tool_results, both passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [X] T021 [P] Say in docs/guides/ai-composer.md ("Transcripts and replay") and docs/cli/README.md (replay file) that a redacted recording can stop a replay on an unchanged song (done: docs/guides/ai-composer.md:1239-1242 "Transcripts and replay" and docs/cli/README.md:4849-4850 say it, commit 5a446791c7)
- [X] T022 Build and run the regex of quickstart.md; save the log (done: the 6 tests of the quickstart regex passed: docs.audit_fields at fd41692173 (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log), the other 5 in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [x] T023 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4170-tool-blamed-after-redaction.patch in a build of its own: test_audit and core.mg4170_replay_tool_results are red; save the log (ticked from C:/GIT/MidiGenesis-tmp/slot4-next/plbatch1-4170-test.log, 2026-12-26 at 432cb8db7c: both red; green without the fault before and after, plbatch1-start-test.log, plbatch1-end-test.log)

## Dependencies

- T018 and T019 were written before T020; T022 after T018 to T021; T023 after T022.

- T002, T003 before every later task; T004, T005 before T006; T009 before T010.

## Parallel Example

- T008, T010, T011, T012 after T003 and T009 (one file each except provider_ops_check.cpp, written in one pass).

## Implementation Strategy

US1 is the MVP (the fault); US2 and US3 land in the same change.

## Gate 4c review (2026-12-25)

- T023 stays open: the plant log group-logs/g1/plant-4170-tool-blamed-after-redaction.log ran only core.mg4170_replay_tool_results (red), not test_audit.
