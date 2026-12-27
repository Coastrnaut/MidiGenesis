# Tasks: MG-4734 The first look for a local model server carries no key

**Input**: Design documents from `specs/4734-mg-4734-no-key-in-first-look/`
**Tests**: requested (FR-009)

## Phase 1: Setup

- [x] T001 (judge-4538-join.md; p4-red-before.log) Write the window test against recording listeners in tests/gui/test_mg4734_first_look_no_key.cpp and run it on the unchanged code: red, with the request lines of today (key replaced)

## Phase 2: Foundational

- [x] T002 (judge-4538-join.md; p11-test.log) Add the picked server to the options and the "key needed" addresses to the result in include/midigenesis/qt/local_detect.h ("empty: first look, no key read; set: only this address is asked; any other form is refused with nothing sent")
- [x] T003 (judge-4538-join.md; p11-test.log) Read and send the key only for the picked server, refuse a picked address that is not `http://127.0.0.1:<port>/v1`, and report 401/403 addresses in src/qt/local_detect.cpp (FR-001, FR-002, FR-004, FR-005, FR-006)

## Phase 3: User Story 1 - No program gets my key because it listens on the port (P1)

**Goal**: no first look carries a key. **Independent test**: connectAiSendsNoKey, settingsSendNoKey, startAndReopenAskNobody.

- [x] T004 (judge-4538-join.md; p11-test.log) [US1] Drop the key source from the Connect AI options in src/gui/ai_connection.cpp (FR-001)
- [x] T005 (judge-4538-join.md; p11-test.log) [P] [US1] Detection tests in tests/qt/test_local_detect.cpp: the first look never asks for the key; the gates hold for a picked look (FR-001, FR-008)

## Phase 4: User Story 2 - My own server that asks for its key still works (P1)

**Goal**: one press asks the named server with its key. **Independent test**: pickedServerGetsItsKey, withoutStoredKeyNoPick, onlyThePickedOfTwo.

- [x] T006 (judge-4538-join.md; p11-test.log) [US2] Name the server, enable the button when its key is stored, and start one look there on the press, in src/gui/ai_settings_page.h and src/gui/ai_settings_page.cpp (FR-002, FR-003, FR-004)
- [x] T007 (judge-4538-join.md; p11-test.log) [P] [US2] Detection tests in tests/qt/test_local_detect.cpp: only the picked address is asked, a foreign address is refused, a wrong key is not repeated or printed (FR-004, FR-005, FR-006)

## Phase 5: Polish

- [x] T008 (judge-4538-join.md, by reading) Note in specs/589-mg-589-local-model-auto-detect/amendments/001.md that FR-011 is replaced
- [x] T009 (judge-4538-join.md; pl4734-run.log, 4 of 4) Plants, each red in the one test function named for it: the old behaviour in the detection (pl4734-old, connectAiSendsNoKey), a pick that asks every port (pl4734-allports, onlyThePickedOfTwo), Retry with another key store (pl4734-retry, retrySendsOnlyItsOwnKey) and a key of another port (pl4734-keyport, keyOfAnotherPort), then green again; logs in C:/GIT/MidiGenesis-tmp/slot4-next/ (FR-009)
- [x] T011 (judge-4538-join.md; p11-test.log) Retry: read the key from the window's store in src/gui/ai_connection_wiring.cpp; window test with a second keyed server that must stay unasked (FR-007)
- [x] T012 (judge-4538-join.md; p11-test.log) Texts: shorten the token sentence (src/qt/local_detect.cpp) and drop the two "nothing is contacted/sent" claims (src/gui/ai_settings_page.cpp, src/gui/connect_claude_dialog.cpp) (FR-010)
- [x] T013 (judge-4538-join.md; p11-test.log) [US2] A keyed server beside one without a usable model, the order of naming, and the keyboard after the press, in src/gui/ai_settings_page.cpp; tests keyedServerBesideAnUnusableOne, savedAddressIsNamedFirst, storedKeyIsNamedFirst, secondPressSavesNothing in tests/gui/test_mg4734_first_look_no_key.cpp (FR-002, FR-003)
- [x] T014 (judge-4538-join.md, by reading) The token field that does not exist and the new step in docs/guides/ai-composer.md (FR-010)
- [x] T010 (judge-4538-join.md; p11-test.log) Existing local server tests (Check status, Retry, requests) pass unchanged (FR-007)

## Dependencies

T001 -> T002 -> T003 -> T004 and T006 -> T009 -> T010. T005 and T007 share one file and follow T003. T008 is independent.

## Implementation strategy

US1 is the smallest safe step, but it joins together with US2: alone it would lock out protected servers.
