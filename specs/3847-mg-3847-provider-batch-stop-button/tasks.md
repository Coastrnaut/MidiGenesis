# Tasks: Stop button for a provider batch (MG-3847)

**Input**: Design documents from `specs/3847-mg-3847-provider-batch-stop-button/`
**Tests**: requested by AC-1 (mock provider, no resend, record, shortcut, accessible name, planted resend).

## Phase 1: Setup

- [ ] T001 Create the QtTest program tests/gui/test_batch_stop.cpp (picked up by the tests/gui/test_*.cpp glob as CTest `test_batch_stop`, offscreen, loopback stand-in tests/support/mock_http_server.h)

## Phase 2: Foundational

- [ ] T002 Add `std::optional<std::string> outcome` to `BatchRequestRecord` ("answered" or "cancelled", "only in a record whose state is cancelled") in include/midigenesis/ai/batch_send.h; write it in `BatchRecord::toJson` only when set, read it in `fromJson` (absent: none; any other value: `batch.record_invalid`), in src/ai/provider/batch_send.cpp
- [ ] T003 In `BatchSender::close` with `cancelled`, set each request's outcome: `cancelled` when no result was used or the result's failure kind is Cancelled, otherwise `answered`; finished batches keep no outcome, in src/ai/provider/batch_send.cpp

## Phase 3: User Story 1 - Stop an open batch (P1)

- [ ] T004 [US1] Add `QString stopBatches()` to ProviderStudio: refuses with "There is no open batch." when none is open or the window is busy; for each open batch runs `sender.cancel(id)` off the UI thread once, books, and returns "Batch <id> was stopped. Answered: <names or none>. Cancelled: <names or none>. Nothing was sent again." (other-address refusal: the sender's message, batch stays open), in src/gui/provider_studio.h and src/gui/provider_studio.cpp
- [ ] T005 [US1] Add the button `studioBatchStop` "Stop the batch (Alt+W)" after `studioBatchCollect`, enabled only with an open batch and not busy (where the collect button's state is set), connected to `stopBatches()`, in src/gui/provider_studio.cpp
- [ ] T006 [US1] Test: not processed -> one cancel POST, zero submissions after Stop, record state cancelled with outcome cancelled, note names it; Send/Stop/Get results afterwards send nothing, in tests/gui/test_batch_stop.cpp
- [ ] T007 [US1] Test: answered before the cancel took effect -> answer kept and shown, outcome answered; finished batch (Get results) record has no outcome field, in tests/gui/test_batch_stop.cpp
- [ ] T008 [US1] Test: planted resend (a copy of the request list with one extra submission after the Stop) is reported by the resend check, the real list reports 0, in tests/gui/test_batch_stop.cpp

## Phase 4: User Story 2 - Keyboard and accessibility (P1)

- [ ] T009 [US2] Accessible name "Stop the open batch; nothing is sent again", description "Shortcut Alt+W", QShortcut Alt+W with Qt::WidgetWithChildrenShortcut on the provider window clicking the button when enabled, tab order after `studioBatchCollect`, in src/gui/provider_studio.cpp
- [ ] T010 [US2] Test: Alt+W with focus in the window stops the batch; with no open batch contacts nothing; accessible name unique in the window; no main menu title uses B as access key, in tests/gui/test_batch_stop.cpp

## Phase 5: Polish

- [ ] T011 Build test_batch_stop and mg_studio_tests; run test_batch_stop, test_batch_control, test_batch_resume and `backlog.cap_0044.*` through the test token
- [ ] T012 Regenerate tests/resources/generated/engineering/rounds/round3/ux/inventory.md (`mg_repo_check ux-inventory generate`), run `mg_repo_check ux-capability`, `ia-catalogue`, `panel-reference` and fix any entry the new control needs

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006-T008 -> T009 -> T010 -> T011 -> T012 (T006-T008, T010 share one test file).

## Implementation strategy

US1 and US2 together are the MVP; the acceptance names both.
