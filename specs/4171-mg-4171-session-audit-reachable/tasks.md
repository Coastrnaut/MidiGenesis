# Tasks: The session audit redacts tool calls and says when it redacted anything (MG-4171 part A)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audit-transcript.md
**Tests**: requested (lead: tests on every fault); written now, run owed to the combined build (T007).

## Phase 1: Setup

- [X] T001 Confirm `redactSurfaceText` and `mg::Json` are reachable from src/ai/consent/audit.cpp (already included: midigenesis/ai/redaction_surfaces.h, midigenesis/core/project.h)

## Phase 2: Foundational

- [X] T002 Add `Json redactJson(const Json&, const PrivacyPolicy&)` in the anonymous namespace of src/ai/consent/audit.cpp: string values redacted with `redactSurfaceText` "at any depth"; object keys, numbers, booleans and null unchanged (FR-001, research R2)

## Phase 3: User Story 1 - tool calls hold no private text (P1)

**Independent test**: a scripted answer whose tool input holds a path and a personal name in a nested string and an array.

- [X] T003 [US1] In src/ai/consent/audit.cpp build the kept request text with a `redact` switch: per turn, after its line, `  tool_call <name> <id>: <compact JSON of the input>` and `  tool_result <id>[ (error)]: <content>` (Clarifications, data-model), redacted when the switch is on; in `RecordingProvider::send` keep `t.toolCalls` with each `input` passed through `redactJson`, id and name as received (FR-001, FR-002)
- [X] T004 [P] [US1] Add `toolCallsAreRedactedLikeText` to tests/unit/test_audit.cpp: kept tool call holds `[path]`-style markers at the same places, no planted value, same name and id; a request carrying an earlier tool call and an error tool result with a path shows both lines redacted, with ` (error)`; an exchange with nothing to redact keeps the tool calls equal (US1 AS1-AS3, SC-001)

## Phase 4: User Story 2 - the flag covers anything kept (P1)

- [X] T005 [US2] In `RecordingProvider::send` set `redactionAltered` when the response text or any kept tool call input differs from what was received; request redaction does not set it (FR-003, analysis A1); update the AuditTranscript comment in include/midigenesis/ai/audit.h
- [X] T006 [P] [US2] Add `flagCoversWhatAReplayServes` to tests/unit/test_audit.cpp: four exchanges (answer only, tool input only, request only, none) give true, true, false, false, and the request-only one keeps a redacted request text; a replay of the tool-input-only audit reports `redactionAltered()` after serving it (US2 AS1-AS4, SC-002)

## Phase 5: User Story 3 - nothing kept without the switch (P2)

- [X] T007 [P] [US3] Add `nothingKeptWithoutTranscript` to tests/unit/test_audit.cpp: transcript off, planted values in request, answer text and tool input; no record has a transcript and the serialised audit holds no planted value (US3 AS1, FR-004, SC-003)

## Phase 6: Polish

- [X] T008 Re-read the existing cases of tests/unit/test_audit.cpp, tests/qt/test_audit_replay.cpp and the replay case of tests/cli/studio/provider/studio_provider_check.cpp against the change; note each that could change value (SC-004, FR-005, FR-006)
- [X] T009 Owed to the combined build: build and run `^(test_audit|test_audit_replay|test_privacy|test_mg3474_redaction_parity|core\.r6_tool_result_redaction|core\.r6_studio_(provider_select|consent_flag|no_fallback)|core\.mg4170_replay_tool_results)$` (quickstart.md); record the result (done: the 9 tests of the regex passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)

## Phase 7: User Story 1 - a value under a credential name (reader's finding, 2026-12-23)

- [X] T010 [P] [US1] Add `credentialNamesAreRedactedInToolCalls` to tests/unit/test_audit.cpp: an invented value under each name of the Clarifications (also `apiKey`, `API-KEY`, `accessToken`), and nested a string, a number, a list and null; "every value under a credential name, of any type except null, becomes `[secret]`" in the kept tool call and the kept request line, equal to what `sanitizeRequest` makes of it; the flag is true, and false for a value that already is `[secret]` (FR-001, FR-003, SC-001) (done: test_audit, which holds credentialNamesAreRedactedInToolCalls (tests/unit/test_audit.cpp:425), passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [X] T011 [P] [US1] Add `savedFileHoldsNoCredentialOfAToolCall` to tests/qt/test_audit_replay.cpp: save the audit as a plain file, read its bytes, find no invented value; the loaded record holds `[secret]` and the flag (SC-001) (done: test_audit_replay, which holds savedFileHoldsNoCredentialOfAToolCall (tests/qt/test_audit_replay.cpp:187), passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [X] T012 [US1] Make the send path's walk public as `redactJson(value, policy, report = nullptr)` in include/midigenesis/ai/privacy.h and src/ai/consent/privacy.cpp, use it in `sanitizeRequest` and in src/ai/consent/audit.cpp, and delete the recorder's own walk there (FR-001) (done: redactJson is in include/midigenesis/ai/privacy.h and used by src/ai/consent/audit.cpp; test_audit, test_audit_replay and test_privacy passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [ ] T013 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4171-names-not-checked.patch in a build of its own: test_audit, test_audit_replay and core.mg4170_replay_tool_results are red; save the log

## Dependencies

T001 -> T002 -> T003 -> T005. T004 after T003, T006 after T005, T007 any time. T008 after T005, T009 last.
T010 and T011 were written before T012; T009 runs after T012 and covers them; T013 after T009.

## Strategy

US1 and US2 together are the fix of the planted fault; US3 guards the existing rule.

T008 result (by reading): test_audit cases keep their values (no request there carries tool calls, so the request text
is unchanged; t0 is still flagged by its answer text); test_audit_replay:114 stays false (request redaction does not set
the flag, analysis A1); r6_studio_provider_check:227 checks only that the flag is a boolean; test_mg3474_redaction_parity
records no tool calls and still finds `redactSurfaceText(` and no `std::regex` in audit.cpp, so it is added to the run.

## Phase 8: Convergence

- [ ] T014 (Closed, not built: the person's switch is Tools > Transcripts (MG-4207), which keeps the text through the same cleaning. ProviderOptions::auditTranscript has no product setter on purpose, MG-4207 FR-004.) Give the person a product control (studio setting or CLI flag) that sets ProviderOptions::auditTranscript, with consent, so the redacted transcript path is reachable, per FR-001/FR-002/FR-003 (missing)
- [ ] T015 (Closed, not built: the person's switch is Tools > Transcripts (MG-4207), which keeps the text through the same cleaning. ProviderOptions::auditTranscript has no product setter on purpose, MG-4207 FR-004.) Add a registered gate test that turns the transcript on through that product entry point and finds no planted value in the saved audit, per SC-001/SC-002 (missing)
- [ ] T016 Run the planted patch of T013 and keep its log, per T013 (partial)

## Gate 4c review (2026-12-25)

- T013, T016 open: planted-4171-names-not-checked.patch exists in spec-handover but no red log of it is saved.
- T014, T015 open: no studio setting or CLI flag sets auditTranscript, and no gate test goes through one.
