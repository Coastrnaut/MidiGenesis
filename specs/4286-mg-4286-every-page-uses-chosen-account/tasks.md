# Tasks: Every page uses the Claude account the person chose

**Input**: Design documents from `/specs/4286-mg-4286-every-page-uses-chosen-account/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/every-page-account.md, quickstart.md

**Tests**: required (FR-010): red first, in a commit of their own without the fix, through the studio window, invented keys, MOCK only.

**Boxes**: a box is ticked only from a build or test log. Nothing is built before the lead's go.

## Phase 1: Setup

- [X] T001 Register the named tests `backlog.mg_4286.*` in tests/qt/CMakeLists.txt after the MG-4281 block

## Phase 2: Foundational

- [X] T002 The studio window with a key file of two accounts, another account's stored key, a MOCK adapter that notes whose key a
  request carried, a stand-in server on 127.0.0.1 and no way out of the computer, in tests/support/studio_accounts.h

## Phase 3: User Story 1 - No page bills an account I did not choose (P1)

**Goal**: Compose, the Composer session, the status check and the batch use the chosen account or refuse by name.

**Independent Test**: `ctest -R "^backlog\.mg_4286\.(compose|session|status|batch|removed|chosen)"`

- [X] T003 [US1] Red tests `compose_refused`, `session_refused`, `status_check_refused`, `batch_refused` (each: file missing with and
  without a picked account, account not in the file), `batch_results_refused`, `removed_stored_key_refused` and the controls
  `chosen_account_used` and `rejected_accounts_refused` (the second one added with the fix) in tests/gui/test_mg4286_every_page_account.cpp
- [X] T004 [US1] `applyKeySelection` leaves no account active when the choice cannot be used; `hasUsableKey`, `providerGateReason` and
  `claudeConfig` follow the choice, in src/gui/panels.cpp
- [X] T005 [US1] The Models panel's account line, and in src/gui/provider_studio.cpp the credential line and the notes of refused
  results and stops, name the reason and no other key as active, in src/gui/panels.cpp and src/gui/provider_studio.cpp

## Phase 4: User Story 2 - Retry checks the account I chose (P1)

**Goal**: the check carries the chosen account's key at the press, or nobody is asked and the reason is announced.

**Independent Test**: `ctest -R "^backlog\.mg_4286\.retry"`

- [X] T006 [US2] Red tests `retry_refused` (three cases) and `retry_uses_chosen_account` (also after a switch) in
  tests/gui/test_mg4286_every_page_account.cpp
- [X] T007 [US2] `claudeChecker` takes MG-4281's reason and key source in src/gui/ai_connection.cpp; the wiring asks for a new checker at
  every press in src/gui/ai_connection_wiring.h and src/gui/ai_connection_wiring.cpp
- [X] T008 [US2] The code `status.account_unusable` is announced as "was not asked" with the reason in
  include/midigenesis/ai/connection_status.h and src/ai/provider/connection_status.cpp

## Phase 5: User Story 3 - After Replace key I know which key is used (P2)

**Goal**: the pasted key is the choice, and the page says so.

**Independent Test**: `ctest -R "^backlog\.mg_4286\.replaced"`

- [X] T009 [US3] Red test `replaced_key_is_used` (also: refused and failed saves, and an account chosen in the Models panel meanwhile) in
  tests/gui/test_mg4286_every_page_account.cpp
- [X] T010 [US3] `replaceKey` chooses the stored key and says so; `saveSettings` keeps the stored key file and account, in
  src/gui/ai_settings_page.h and src/gui/ai_settings_page.cpp
- [x] T011 (2026-12-30, from the log: gate MG-1807 run 20261230T185651Z at 25f1369be9, C:/GIT/MidiGenesis-tmp/evidence-backup-g29/test-product.log, sha256 53407c28ef: backlog.mg_4286.classic_window_reads_again no. 2717 Passed; the code is src/gui/settings_window.cpp:347) [US3] In the classic window the Models panel reads the settings again after a change, in src/gui/settings_window.cpp

## Phase 6: Polish

- [X] T012 Planted faults as patches in C:/GIT/MidiGenesis-tmp/spec-handover: planted-4286-silent-fallback.patch,
  planted-4286-retry-stored-key.patch, planted-4286-replace-not-chosen.patch; each makes its tests in quickstart.md fail
- [X] T013 (2026-12-30, closeout/reads-g22-c.md) Red with the fix's part taken out (planted runs of 2026-12-23 on e5f6daf824:
  joint-23dec-planted-rounds.txt rounds D and E, joint-23dec-planted-switched.txt): each of the ten `backlog.mg_4286.*` tests
  of commit 3bb541766c but the control `chosen_account_used` fails. Not run on 3bb541766c itself. Never red:
  `rejected_accounts_refused` (a control that came with the fix), and, as separate parts, Retry's new checker at every press,
  FR-007 and the refusal texts.
- [X] T014 (2026-12-30, from the log: gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log: all backlog.mg_4280, 4281, 4286 and 4287 tests and the neighbours of quickstart.md that the gate runs Passed) Green on the fix: `^backlog\.mg_(428[0167])\.` and the neighbours listed in quickstart.md

## Dependencies

T001 and T002 come first. The stories are independent of each other after them, but `retry_refused` reads the same refusal as story 1.
Red tests of a story before its code. T013 before T014. No task is marked parallel: the stories share one test file.

## Implementation Strategy

Story 1 alone is the smallest delivery: it covers every billed request. Stories 2 and 3 follow in the same change.

## Phase 7: Convergence

- [X] T015 `batch_results_refused` also shows that the batch is really still open (its results are asked for with the chosen account's key
  once the file is back) and that a file deleted while the studio is open stops nobody before the next load, in
  tests/gui/test_mg4286_every_page_account.cpp per FR-004 and Edge Cases (partial)
- [X] T016 `replaced_key_is_used` also covers the batch and Retry in tests/gui/test_mg4286_every_page_account.cpp per SC-004 (partial)

## Phase 8: Repair after the independent reading

- [X] T017 [US3] Red test `replace_keeps_other_settings` (a limit lowered and a model changed while the page is open), in a commit of its
  own, in tests/gui/test_mg4286_every_page_account.cpp per FR-006 and US3/AC4
- [X] T018 [US3] Replace key saves the settings as just read with only the account changed, in src/gui/ai_settings_page.h and
  src/gui/ai_settings_page.cpp per FR-006
- [X] T019 Planted fault C:/GIT/MidiGenesis-tmp/spec-handover/planted-4286-replace-old-copy.patch makes `replace_keeps_other_settings` fail
