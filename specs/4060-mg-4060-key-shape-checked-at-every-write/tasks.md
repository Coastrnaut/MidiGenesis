# Tasks: The key shape is checked at every write of a Claude key

**Input**: Design documents from `specs/4060-mg-4060-key-shape-checked-at-every-write/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/key-shape.md

**Tests**: asked for by SC-001 to SC-005. Synthetic values and stores in memory only.

## Phase 1: Setup

- [X] T001 Put the 14 values of MG-1300 AC-2 and `platform.claude.com/settings/keys` with and without `https://` with their
  reason codes in `tests/support/wrong_claude_keys.h`, with one helper that says whether a text holds a part of 8 characters (9a7ccc2334; tests/support/wrong_claude_keys.h:16-34, 16 values; `holdsPartOf` :38)

## Phase 2: Foundational (blocks all stories)

- [X] T002 Add `validateClaudeKey` (codes of data-model.md: `cred.empty`, `cred.too_short`, `cred.too_long`, `cred.bad_chars`,
  `cred.wrong_provider`, `cred.web_address`) in `include/midigenesis/ai/claude_connect.h` and
  `src/ai/provider/claude_connect.cpp` (src/ai/provider/claude_connect.cpp:135-149; include/midigenesis/ai/claude_connect.h:42-45)
- [X] T003 Let `validateKeySecret` in `src/ai/keys/key_ring.cpp` and `validateApiKeyShape` in `src/ai/keys/keyfile.cpp` call it;
  correct the comments in `include/midigenesis/ai/key_ring.h` and `include/midigenesis/ai/keyfile.h` (src/ai/keys/key_ring.cpp:75, src/ai/keys/keyfile.cpp:73; comments key_ring.h:48, keyfile.h:23)
- [X] T004 Add `validateClaudeApiKey`, `writeClaudeKey` and `readClaudeKey` in `include/midigenesis/qt/credentials.h` and
  `src/qt/credentials.cpp`; `makeCredentialSource` reads the store and the developer variable through the full check (include/midigenesis/qt/credentials.h:28, 42, 45; src/qt/credentials.cpp:35-60, makeCredentialSource :121, :125)

## Phase 3: User Story 1 - A wrong value never replaces the working key (P1)

**Goal**: 0 writes and the old key kept on every route. **Independent test**: `backlog.mg_4060.us1_*`

- [X] T005 [US1] Use `writeClaudeKey` in `src/qt/ai_account.cpp`, `src/gui/panels.cpp` (saveApiKey), `src/qt/key_ring_vault.cpp`,
  `src/qt/claude_connect_service.cpp` (storeKey) and `src/qt/providersettings.cpp`; mark the one restore line of the rollback (ai_account.cpp:35, panels.cpp:1123, key_ring_vault.cpp:18, claude_connect_service.cpp:127, providersettings.cpp:222; the restore line claude_connect_service.cpp:211 is marked)
- [X] T006 [P] [US1] Core check of all validators, limits 20 and 512, kept old codes, and the source check for writes around
  the common step, in `tests/core_standalone/claude_key_shape_check.cpp` (backlog.mg_4060.us1_one_shape_check, us1_no_write_around: pass)
- [X] T007 [P] [US1] Service routes without windows: account service, vault, connect commit, old settings file, key file, each
  with a counting store, 16 values, and the length-only plant; the token of a compatible server with a foreign prefix is still
  stored and read (FR-009), in `tests/qt/claude_key_writes_check.cpp` (us1_write_routes, us1_old_settings_and_key_file, tokens_and_rollback: pass; FR-009 token at claude_key_writes_check.cpp:261-282)
- [X] T008 [P] [US1] The person's way, offscreen: settings page Replace, Models panel Save key and both account saves, connect
  dialog, Keys panel, in `tests/gui/claude_key_routes_check.cpp` (us1_settings_page, us1_models_panel, us1_connect_dialog, us1_keys_panel: pass)
- [X] T009 [P] [US1] The command's way: `studio keys add` and `studio keys import` with a vault in memory, in
  `tests/cli/studio/keys/key_shape_commands_check.cpp` (us1_key_commands: pass)

## Phase 4: User Story 2 - A wrong value that is already stored is never sent (P1)

**Goal**: 0 requests for a stored wrong value, and the person is told. **Independent test**: `backlog.mg_4060.us2_*`

- [X] T010 [US2] `src/qt/key_ring_vault.cpp` reads through `readClaudeKey`; `src/qt/ai_account.cpp` (keyState, testKey),
  `src/gui/panels.cpp` (hasApiKey, status, gate reason) and `src/gui/ai_connection.cpp` name a stored value that is not usable (key_ring_vault.cpp:49; ai_account.cpp:27, 39; panels.cpp:1115-1120; ai_connection.cpp:278-282, 506)
- [X] T011 [US2] Read tests: the four sources hand out nothing, a Claude request with a scripted transport makes 0 requests, in
  `tests/qt/claude_key_writes_check.cpp`; the sentences on the settings page, in the Models panel and of the connection in
  `tests/gui/claude_key_routes_check.cpp` (us2_stored_value_never_sent, us2_stored_value_named: pass)

## Phase 5: User Story 3 - The address of the key page is recognised (P2)

- [X] T012 [US3] Add `platform.claude.com`, `claude.com` and `anthropic.com` to the host list in
  `src/ai/provider/claude_connect.cpp`; the four address forms run on every route through the list of T001, and the connect
  check of `tests/core_standalone/provider_key_guard_check.cpp` gets the two new forms (claude_connect.cpp:97 host list; provider_key_guard_check.cpp:85-86; backlog.cap_0014.ac02/ac03 pass)

## Phase 6: Polish

- [X] T013 Register the tests in `tests/core/CMakeLists.txt`, `tests/qt/CMakeLists.txt` and `tests/cli/studio/keys/keys.cmake`,
  and in `tests/governance/gate_core_step/core-step-dropped-tests.tsv` when a test is not part of the core step (tests/core/CMakeLists.txt:2351-2353, tests/qt/CMakeLists.txt:1067-1068, tests/cli/studio/keys/keys.cmake:35-36; dropped-list rows in a4066c8d20)
- [X] T014 By-hand plants in the product, one at a time, each reverted: (a) `validateClaudeKey` without the provider and address
  rules, (b) Replace with `validateApiKey`, (c) saveApiKey straight to the store, (d) the vault with `validateApiKey`, (e)
  `makeCredentialSource` with `validateApiKey`. Note which test fails for each (batch P, plan.md Results: (a) A, (b) B, (c) C, (d) D, (e) E and the address rule F each caught)
  Result 2026-12-22 (Release, slot build): (a) all but `us1_connect_dialog`, (b) `us1_settings_page` and `us1_write_routes`,
  (c) `us1_models_panel`, (d) `us1_write_routes` and `us1_keys_panel`, (e) `us2_stored_value_never_sent`,
  `us2_stored_value_named` and `tokens_and_rollback`; and (f) the claude.com addresses not known: all but `tokens_and_rollback`.
  `us1_no_write_around` reads the sources and fails for every plant that stands in them
- [X] T015 Run the neighbouring tests (credentials, key file, key ring, connect, AI settings, provider panels, key commands) and
  put the new codes in the docs that list codes, if one does (evidence/after.log: 28 of 28 and cap_0014 3 of 3; no doc lists the cred.* codes, so no doc change)
  Result: all pass; no guide lists the codes. `governance.interface_index` fails on this branch for seven `studio listen` rows
  that are out of date on its base and not touched here

## Dependencies

T001 and T002 to T004 first. US1 (T005) before US2 (T010) in the files they share. T006 to T009 are parallel. T013 before any
test run; T014 after all tests pass.

## Implementation Strategy

US1 with US2 is the smallest useful step: the working key is safe and a stored foreign key stays on the computer. US3 follows
in the same change, because the lead asked for it.

## Convergence (2026-12-22)

Read: spec, plan, tasks, the code and the tests. Person's way: settings page Replace, Models panel Save key and both account saves, connect dialog, Keys panel (offscreen, fields and buttons) and `studio keys add|import` through the command dispatcher.

| Item | Where in the code or tests | Proof |
|---|---|---|
| FR-001 | `src/ai/provider/claude_connect.cpp:135`; `src/ai/keys/key_ring.cpp:75`; `src/ai/keys/keyfile.cpp:73`; `src/qt/credentials.cpp:37` | us1_one_shape_check: three validators, 16 values, one code each |
| FR-002 | `src/qt/credentials.cpp:45`; `src/qt/ai_account.cpp:35`; `src/gui/panels.cpp:1121`; `src/qt/key_ring_vault.cpp:18`; `src/qt/claude_connect_service.cpp:127`; `src/qt/providersettings.cpp:222` | us1_write_routes, us1_old_settings_and_key_file, us1_no_write_around (source check with a planted line); tokens_and_rollback for the exception |
| FR-003 | `src/ai/keys/key_ring.cpp:75`; `src/ai/keys/keyfile.cpp:73` | us1_key_commands, us1_old_settings_and_key_file, us1_one_shape_check |
| FR-004 | `tests/qt/claude_key_writes_check.cpp:88`; `tests/gui/claude_key_routes_check.cpp:220`; `tests/cli/studio/keys/key_shape_commands_check.cpp:107` | store, ledger and key file compared byte for byte after each refusal |
| FR-005 | `src/ai/provider/claude_connect.cpp:146`; `tests/support/wrong_claude_keys.h:38` | every route: the code, the reason in words, no 8-character part of the value |
| FR-006 | `src/qt/credentials.cpp:54`; `src/qt/key_ring_vault.cpp:49`; `src/gui/ai_connection.cpp:273` | us2_stored_value_never_sent: store, ring, developer variable; key file in us1_one_shape_check |
| FR-007 | `src/qt/ai_account.cpp:18`; `src/gui/panels.cpp:1016`; `src/gui/ai_connection.cpp:470` | us2_stored_value_named: settings page, Models panel, send gate, connection |
| FR-008 | `src/ai/provider/claude_connect.cpp:97` | us1_one_shape_check (other letter case, http, short forms); the two address values run on every route |
| FR-009 | `src/qt/credentials.cpp:25` | tokens_and_rollback: hf_ token still stored and read |
| FR-010 | `src/ai/provider/claude_connect.cpp:144` | us1_one_shape_check: old codes at 0, 19, 20, 512, 513; test_credentials, test_key_file |
| SC-001 | `tests/qt/claude_key_writes_check.cpp:130`; `tests/gui/claude_key_routes_check.cpp:105` | 0 writes for 16 of 16 values on each route |
| SC-002 | `tests/qt/claude_key_writes_check.cpp:220` | 0 connections for 16 of 16 values; a right key sends once per source |
| SC-003 | `tests/support/wrong_claude_keys.h:38` | all routes |
| SC-004 | `tests/core_standalone/claude_key_shape_check.cpp:40`; `tests/qt/claude_key_writes_check.cpp:148` | planted in the tests; by hand in the product, see T014 |
| SC-005 | `tests/gui/claude_key_routes_check.cpp:108`; `tests/cli/studio/keys/key_shape_commands_check.cpp:95` | 5 of 5 surfaces |
