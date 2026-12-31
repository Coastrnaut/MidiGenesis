# Tasks: MG-1359 Free-text requests go to the local model first

**Input**: Design documents from `specs/1359-mg-1359-privacy-provider-provider-keys-and-connection-system-create/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, quickstart.md

**Tests**: the acceptance proof is the work. Scripted loopback and Claude stand-ins only (marked mock); zero outbound
connections; no spend.

**CTest regex** (targeted run after the final `git merge main`):
`^(backlog\.cap_0073\.ac01_route_free_text_request_local_model_|test_ai_connection_e2e|gui\.r6_connect_.*|test_start_screen)$`

**Planted faults** (each tried once by hand to see the slot fail, then reverted; named in the report):
- **F1** `claude_->setDefault(true)` in the `LocalModelOfferDialog` constructor (src/gui/ai_connection.cpp ~line 561).
- **F2** `openClaude()` called in `StudioConnectionFlow::start` before the detection starts.
- **F3** `ProviderChoice provider = ProviderChoice::Claude` in include/midigenesis/qt/providersettings.h:50.
- **F4** after a local plan-request failure, the flow switching its target to Claude instead of announcing offline.

## Phase 1: Setup

- [x] T001 (outside reader, closeout/reads-night-2.md section 26) Read `localJourney` in tests/gui/test_ai_connection_e2e.cpp (line ~505) and reuse its set-up helpers
  (`MockHttpServer`, `MockModels`, `opts`, `storedSettings`, `findStudioAiConnection`) for the new slot

## Phase 2: Foundational

- [x] T002 (outside reader, closeout/reads-night-2.md section 26) Declare the private slot `freeTextLocalFirst()` in the `TestAiConnectionE2e` class in
  tests/gui/test_ai_connection_e2e.cpp (beside `localJourney`, line ~251)

## Phase 3: User Story 1 - Local first, cloud only by choice (P1)

**Goal**: the named proof. **Independent test**: `backlog.cap_0073.ac01_route_free_text_request_local_model_`.

- [x] T003 (outside reader, closeout/reads-night-2.md section 26) [US1] In `freeTextLocalFirst`: assert the fresh settings folder stores `ProviderChoice::Offline` before the
  window opens (FR-003) in tests/gui/test_ai_connection_e2e.cpp
- [x] T004 (outside reader, closeout/reads-night-2.md section 26) [US1] Compose with AI; wait for `LocalModelOfferDialog`; assert that the Claude button
  is not default; send Return, then Esc: nothing is chosen (MG-4864, clarified 2026-12-30); press the button of the local model; assert the online offer is Connected with a non-remote LocalCompatible
  target (FR-001) in tests/gui/test_ai_connection_e2e.cpp
- [x] T005 (outside reader, closeout/reads-night-2.md section 26) [US1] Send the brief prompt through the AI song flow; assert the plan request reached the loopback stand-in,
  the second loopback stand-in got 0 requests and `models->calls == 0` (FR-002, SC-001) in tests/gui/test_ai_connection_e2e.cpp
- [x] T006 (outside reader, closeout/reads-night-2.md section 26) [US1] Script the loopback stand-in to answer HTTP 500 and trigger a second plan request; assert `fallbackAnnounced()`,
  no plan or offline song, the stored provider still the local model, one request only, and 0 Claude contacts (FR-004) in
  tests/gui/test_ai_connection_e2e.cpp
- [x] T007 (outside reader, closeout/reads-night-2.md section 26) [US1] Open a second window on a settings folder written with `ProviderChoice::Claude`; assert the stored choice
  reads back unchanged and `models->calls == 0` until the person acts (FR-005, SC-003) in tests/gui/test_ai_connection_e2e.cpp
- [x] T008 (outside reader, closeout/reads-night-2.md section 26) [US1] Register `add_test(NAME backlog.cap_0073.ac01_route_free_text_request_local_model_ COMMAND mg_studio_tests
  test_ai_connection_e2e freeTextLocalFirst)` with TIMEOUT 300 and the offscreen ENVIRONMENT
  (`PATH=${MG_QT_BIN_DIR}...;QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=...`) inside `if(TEST test_ai_connection_e2e)` in
  tests/online_offer.cmake
- [ ] T009 [US1] (not run; the plants wait for the owner's yes) Try plants F1-F4 one at a time in src/gui/ai_connection.cpp and include/midigenesis/qt/providersettings.h,
  confirm the slot fails for each, revert each; if the slot fails on clean main, fix the breaking path in
  src/gui/ai_connection.cpp (studio-window change) and report it

## Phase 4: Polish

- [x] T010 (outside reader, closeout/reads-night-2.md section 26) Run the targeted regex above through the test token after the final `git merge main`; report per test

## Dependencies

T001 -> T002 -> T003..T007 (same file, in order) -> T008 -> T009 -> T010.

## Parallel examples

T008 (cmake file) can be written beside T003-T007.

## Implementation strategy

One story, one slot; about 1-1.5 h. No interface-index change (test only, unless T009 finds a fix).
