# Tasks: Keep the Claude key for this session only when no keyring is available (MG-1302)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/session-key.md

**Test regex (targeted run)**: `^(backlog\.cap_0016\.ac01_keep_key_session_only_without_keyrin|backlog\.cap_0014\..*|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1302-mg-1302-privacy-provider-provider-keys-and-connection-musician-persi/RESUME.md

## Phase 2: Foundational

- [ ] T002 [P] Declare `enum class KeyCustodyChoice { SessionOnly, WorkOffline, LocalModel }`, `keyCustodyChoiceName` ("session_only | work_offline | local_model") and `keyCustodyChoices(const ConnectError&)` in include/midigenesis/ai/claude_connect.h; implement in src/ai/provider/claude_connect.cpp: "StoreFailed → [session_only, work_offline, local_model]; else []"; leave `connectRecoveryOffers` (:139) unchanged
- [ ] T003 [P] Add `class SessionCredentialStore final : public CredentialStore` (read, write validating with `validateApiKey`, remove, `backendName()` "this session only", `holds(target)`) to include/midigenesis/qt/credentials.h and src/qt/credentials.cpp: memory only; "replacing a value wipes the old one first; remove wipes; destructor wipes all"; no file, setting or environment variable; error messages never hold key text

## Phase 3: User Story 1 - use Claude for this session without a keyring (P1)

**Independent test**: `backlog.cap_0016.ac01_keep_key_session_only_without_keyrin`

- [ ] T004 [US1] Add `commitSessionOnly(std::string_view key, const mg::ai::ValidationOutcome& v, std::shared_ptr<SessionCredentialStore>, std::shared_ptr<ConsentStore>, QString settingsFile = {}, QString target = kClaudeCredentialTarget)` to include/midigenesis/qt/claude_connect_service.h and src/qt/claude_connect_service.cpp: a `StudioConnectCommitPort` over the session store and a refusing stub `ClaudeModelsPort` (any `fetchPage` call fails the commit and counts as a defect), `ClaudeConnector::commit(key, v)`, then the notice "Claude key kept for this session only" first in `notices` and in `statusText`
- [ ] T005 [US1] Write tests/qt/session_key_check.cpp (MOCK keyring `FixedKeyring` and scripted MOCK models port as in tests/qt/key_custody_recovery_check.cpp, canary key containing "fake", QTemporaryDir settings and consent): (1) Unavailable and Locked keyring: connect fails StoreFailed and `keyCustodyChoices` is exactly [session_only, work_offline, local_model] while `connectRecoveryOffers` stays [work_offline, local_model]; (2) `commitSessionOnly` with the failed attempt's outcome connects, models requests stay at the failed connect's count, keyring `stores` does not grow, status holds the notice, settings and consent are written without key text; (3) the session store reads the key back; (3b) a second write replaces it (read gives the new key), `remove` leaves nothing and `holds` is false; (4) destroy store, port and connector, create fresh ones over the same folder: no key is found and a route lookup of `kClaudeCredentialTarget` gives nothing; (5) recursive raw-byte search of the run folder: 0 files with the canary; (6) a working (mock Ok) keyring: stored as before and `keyCustodyChoices` empty for a successful connect; (7) plants: a dialog rule that offers only two choices, and a session store that writes the key to a file in the run folder, each make the check fail
- [ ] T006 [US1] Register `backlog.cap_0016.ac01_keep_key_session_only_without_keyrin` with `mg_add_backlog_qtest(... session_key_check qt/session_key_check.cpp)` and `target_link_libraries(session_key_check PRIVATE mg_qtsupport Qt6::Network)` in tests/qt/CMakeLists.txt (beside the MG-1300 block)

## Phase 4: Polish

- [ ] T007 Add a row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops the new test (kept sorted)
- [ ] T008 Build `session_key_check` and the MG-1300 test targets through the build token and run the targeted regex; record results in RESUME.md
- [ ] T009 Note the GUI split (three choices in src/gui/connect_claude_dialog.cpp, the window-owned session holder passed to the route in src/gui/ai_connection.cpp, wipe on disconnect/forget, clearing the pasted key on cancel) for the lead in RESUME.md

## Dependencies

- T002 and T003 before T004; T004 before T005.

## Parallel examples

- T002 (mg_core) and T003 (mg_qtsupport credentials) touch different files.

## Implementation strategy

One story: T002-T006 is the whole MVP; polish closes it.
