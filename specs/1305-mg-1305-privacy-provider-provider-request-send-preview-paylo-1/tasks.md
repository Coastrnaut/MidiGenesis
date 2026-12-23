# Tasks: MG-1305 Field categories in the send preview, and a way to it from a failure notice

**Input**: specs/1305-mg-1305-privacy-provider-provider-request-send-preview-paylo-1/ (spec, plan, research, data-model,
contracts/field-categories.md, quickstart)

**Split**: MG-1305 = categories (T002-T007); MG-1305-gui = the handoff in the studio window (T008-T013).

**Tests**: loopback mock HTTP servers (tests/support/mock_http_server.h), fake keys planted at run time, no key read from
storage or logged; stand-ins never count as real models.

**CTest regex** (targeted, after the final `git merge main`):
`^(backlog\.cap_0019\.ac0[1-3]_.*|test_payload_inspector|test_payload_inspector_dialog|test_privacy_payload|test_payload_failure_handoff|governance\.interface_index)$`

**New tests**:
- `backlog.cap_0019.ac01_preview_categories_match_wire` = `mg_qt_tests test_payload_inspector fieldCategoriesMatchTheWire`
- `backlog.cap_0019.ac01_preview_mismatch_sends_nothing` = `mg_qt_tests test_payload_inspector previewMismatchSendsNothing`
- `backlog.cap_0019.ac02_failure_notice_opens_payload_dialog` = `mg_studio_tests test_payload_failure_handoff noticeOpensDialogOnItsSession`
- `backlog.cap_0019.ac03_handoff_opens_working_dialog_correct_session` = `mg_studio_tests test_payload_failure_handoff everyEntryPointOpensAWorkingDialog`

**Planted faults** (each tried once by hand, then reverted; the named test must fail):
- **P1** track names listed as staying while the body is built with `shareTrackNames = true`: ac01 categories fail.
- **P2** user name not added as a personal term (seeded user name reaches the wire while listed as staying): ac01 fails.
- **P3** a preview built with other sharing choices approved and the request sent: ac01 mismatch must send 0 requests.
- **P4** a catalogue-only registration: the notice lists `inspectPayload` but `NotificationHub::runAction` has no branch for it: ac02 fails (no dialog).
- **P5** an inaccessible command: `actionInspectPayload` registered with an `enabled` that returns false: ac03 fails (refused shell.command.disabled).
- **P6** the dialog opened on the newest session instead of the failing one: ac02 fails (session B's request shown).

## Phase 1: Setup

- [ ] T001 Read src/qt/payload.cpp:29-135, src/ai/consent/privacy.cpp (RedactionReport, redaction), src/gui/provider_studio.cpp:1020-1079, src/gui/notification_area.cpp:71-82 and include/midigenesis/shell/commands.h:43-60

## Phase 2: Foundational (MG-1305)

- [ ] T002 Add `struct FieldCategory { std::string id; bool sent = false; bool present = false; };` and `std::vector<FieldCategory> payloadFieldCategories(const PrivacyPolicy&, const RedactionReport&, bool hasSongFacts, bool hasTitle, bool hasTrackNames)` to include/midigenesis/ai/privacy.h and src/ai/consent/privacy.cpp with ids in the order "instructions | song_facts | title | track_names | user_name | computer_name | paths | emails | keys" and the rules of data-model.md (title and track_names sent only when shared; user_name, computer_name, paths, emails, keys always local)

## Phase 3: User Story 1 - The preview says what leaves and what stays (P1, MG-1305)

- [ ] T003 [US1] Add `std::vector<mg::ai::FieldCategory> categories;` to `PayloadPreview` (include/midigenesis/qt/payload.h) and fill it in `previewClaudePayload`, `previewClaudeBatchPayload` and `previewCompatiblePayload` (src/qt/payload.cpp) from the same policy and report used for the body; `present` for user_name and computer_name is `report.personal > 0` for both (the report counts personal terms together, data-model.md)
- [ ] T004 [US1] Print the "What leaves and what stays" block of contracts/field-categories.md in `renderPayloadPreview` (src/qt/payload.cpp:109) after the "Redacted before sending" line; keys only as the word "keys"
- [ ] T005 [US1] Slot `fieldCategoriesMatchTheWire` in tests/qt/test_payload_inspector.cpp: seed a user name and computer name as personal terms, a path, an e-mail, a planted fake key, a title and two track names; preview, approve and send to the mock server; for every category with `sent == false` none of its seeded values is in the recorded body; for every `sent == true && present == true` its seeded (redacted) value is; repeat with `shareTitle = true` (scenario 1.2) and a policy-refused request (scenario 1.4: categories shown, `approve` refuses) (faults P1, P2)
- [ ] T006 [US1] Slot `previewMismatchSendsNothing`: preview with default choices, then send a request serialized with `shareTrackNames = true` under that approval; the mock server records 0 requests and the failure is `payload.mismatch` (fault P3)
- [ ] T007 [US1] Register both slots in tests/privacy_provider_r7.cmake inside `if(TEST test_payload_inspector)`: `add_test(NAME backlog.cap_0019.ac01_preview_categories_match_wire COMMAND mg_qt_tests test_payload_inspector fieldCategoriesMatchTheWire)` and `backlog.cap_0019.ac01_preview_mismatch_sends_nothing`, TIMEOUT 300, ENVIRONMENT as test_payload_inspector

## Phase 4: User Story 2 - From a failure notice to the payload dialog (P2, MG-1305-gui)

- [ ] T008 [US2] In src/gui/provider_studio.{h,cpp} keep per session id the renderer of the last request (in memory, dropped on session close) and emit `payloadFailed(QString sessionId, QString code, QString message)` when a send ends with `payload.not_approved`, `payload.mismatch`, `payload.policy_refused` or a `privacy.*` code; other codes emit nothing new
- [ ] T009 [US2] Register the MG-392 command `actionInspectPayload` ("Show what would be sent", needsSong false, mutatesSong false) on the window's dispatcher (src/gui/shell_presentation.cpp), enabled while a payload notice's session is open; its handler opens `PayloadInspectorDialog` with that session's renderer, or says "That provider session is closed; nothing was opened."
- [ ] T010 [US2] On `payloadFailed` post an MG-400 notice (source provider, key `payload:<session>`, severity error, action `{inspectPayload, "Show what would be sent"}`) and add the `inspectPayload` branch to `NotificationHub::runAction` (src/gui/notification_area.cpp:71) that dispatches `actionInspectPayload` for the notice's session
- [ ] T011 [US2] New tests/gui/test_payload_failure_handoff.cpp (picked up by the glob in tests/qt/CMakeLists.txt:521): slot `noticeOpensDialogOnItsSession` (sessions A and B, payload failure in A, run the notice action: one PayloadInspectorDialog showing A's request; network failure: no action; closed session: message, no dialog) (faults P4, P6)
- [ ] T012 [US2] Slot `everyEntryPointOpensAWorkingDialog`: the command from the notice, from the command search (CommandSource::Search) and as a menu source (CommandSource::Menu; the shortcut uses the same dispatcher path) opens a dialog that re-renders on a sharing toggle and closes with "Do not send" as default; 0 requests to the mock server (fault P5)
- [ ] T013 [US2] Register `backlog.cap_0019.ac02_failure_notice_opens_payload_dialog` and `backlog.cap_0019.ac03_handoff_opens_working_dialog_correct_session` (`COMMAND mg_studio_tests test_payload_failure_handoff <slot>`) in tests/privacy_provider_r7.cmake inside `if(TEST test_payload_failure_handoff)`, ENVIRONMENT `QT_QPA_PLATFORM=offscreen` and the Qt PATH, TIMEOUT 300

## Phase 5: Polish

- [ ] T014 Regenerate the interface index for privacy.h and payload.h (tests/resources/generated/reference/interfaces/interface-index.json) and run `governance.interface_index`
- [ ] T015 Try P1-P6 by hand once each and revert; run the regex through the test token after the final `git merge main`

## Dependencies

T002 -> T003 -> T004 -> T005/T006 -> T007. T008 -> T009 -> T010 -> T011/T012 -> T013 (needs T003 for the dialog text).

## Parallel examples

T005 and T006 are separate slots of one file (same author). MG-1305-gui (T008-T013) can start once T003 is merged.

## Implementation strategy

MG-1305 first (no window change); MG-1305-gui after, gated with it or next.
