# Tasks: Looking for a local model obeys Offline (MG-5361)

**Input**: Design documents from `specs/5361-mg-5361-local-detect-obeys-offline/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/look-in-offline.md

**Tests**: asked for; they come before the code.

**Organization**: by user story. A box is ticked only from a build or test log.

## Phase 1: Setup

No setup: no new file and no new test registration.

## Phase 2: Foundational

- [ ] T001 Declare `LocalDetectOptions::liveNetwork` and `DetectState::Offline` in include/midigenesis/qt/local_detect.h, with the name and the text in src/qt/local_detect.cpp

## Phase 3: User Story 1 - Offline means no connection at all (P1)

**Goal**: no connection and no key read while Offline. **Independent test**: count the connections at a stand-in server.

- [ ] T002 [P] [US1] Tests in tests/qt/test_local_detect.cpp: `offlineMakesNoConnection` (Offline, a lost mode, a picked server with a key; the service doesn't start its runner) and `offlineChosenWhileLooking` (1 request, then none)
- [ ] T003 [P] [US1] Test in tests/gui/test_ai_settings_page.cpp: `offlineStopsTheLook` (opening the page and Detect; the reason is shown)
- [ ] T004 [P] [US1] Test of the tooltip in tests/gui/test_unchosen_network_mode.cpp: `tooltipsNameTheBatchThatGoesOn` expects the new sentence
- [ ] T005 [US1] The checks in src/qt/local_detect.cpp: `LocalDetectService::start`, `detectLocalModels`, before a key is read, before each request, and in the transport
- [ ] T006 [US1] Set the source in src/gui/ai_settings_page.cpp (`lookForLocalModel`)
- [ ] T007 [US1] The tooltip of Offline in src/gui/panels.cpp
- [ ] T008 [US1] The line of src/qt/local_detect.cpp in tests/governance/connection-sites.txt becomes `live`

## Phase 4: User Story 2 - The other modes stay as they are (P1)

**Goal**: nothing changes. **Independent test**: the same steps with Local only and online mode.

- [ ] T009 [P] [US2] Test in tests/qt/test_local_detect.cpp: `otherModesLookAsBefore`; the way back in `offlineStopsTheLook`

## Phase 5: Polish

- [ ] T010 The new sentences W9..W12 in the owner's word list; after the owner's yes the guide docs/guides/ai-composer.md (sentence under "Offline.")
- [ ] T011 Build, and run the tests that quickstart.md names

## Dependencies & Execution Order

T001 first. T002 to T004 and T009 before T005 to T008. T010 waits for the owner, T011 for a build.

### Parallel Example

T002, T003 and T004 are in different files.

## Implementation Strategy

One step: both stories are proven by the same change.
