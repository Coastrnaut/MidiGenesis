# Tasks: A local server token can be stored (MG-4613)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/local-token.md, quickstart.md
**Tests**: requested (AC-1, planted "token not written"). In-memory credential store, stand-in loopback server, offscreen
Qt; no network, no live provider.
**Regex**: `^(test_local_compatible|test_ai_account|test_ai_settings_page)$`
**Plants**: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4613/ (README.md states each edit; each breaks product code).
**Owner's yes**: step A (T001-T007) adds no text and can be built now; step B (T008-T011) adds the field and the texts of
contracts/local-token.md, every one of which **waits for the owner's yes**, and starts only after it. If the owner
declines, T012 (the doc-only fallback) replaces step B.

## Phase 1: Setup

- [x] T001 Declare `Result<bool> writeCompatibleToken(CredentialStore& store, const QString& baseUrl, const QString& token)` in include/midigenesis/qt/localserver.h with a comment naming the codes `cred.token_invalid` and `cred.token_needs_tls`

## Phase 2: Foundational (step A)

- [ ] T002 Implement `writeCompatibleToken` in src/qt/localserver.cpp: trim; refuse all but "1..512 characters from `!` to `~`" with `cred.token_invalid` (validateCompatibleToken, T014); refuse `http` when `!endpointIsLoopback(baseUrl)` with `cred.token_needs_tls`; `mg::ai::registerSessionSecret`; `store.write(compatibleTokenTarget(baseUrl), t)`, a store error keeps its code and its message is passed through `redactSecrets`; also register a token read in `makeCompatibleTokenSource` for masking. Plants: plant-4613-fr003-no-tls-rule.patch, plant-4613-fr007-no-mask.patch

## Phase 3: User Story 1 - store a token (P1, step A)

**Goal**: FR-002, FR-006, FR-007. **Independent test**: test_ai_account `localTokenStored`; test_local_compatible `tokenOnlyToItsServer`, `tokenMasked`, `tokenWriteRefusals`.

- [ ] T003 [US1] `AiAccountService::updateLocalConnection(ProviderSettings, endpoint, model, contextTokens, std::optional<QString> token = {})` in include/midigenesis/qt/ai_account.h and src/qt/ai_account.cpp: validate the address as today; a non-empty token goes through `writeCompatibleToken` first; then the old targets are removed as T015 says; an empty or absent token keeps the stored one; the overload returns `Result<LocalConnectionSave>` (new struct in ai_account.h: `ProviderSettings settings; bool tokenStored; QString tokenRemovedFor; std::string tokenRefusal;`) and the existing four-argument `Result<ProviderSettings>` form stays as a wrapper for its current callers; a token refusal still saves the other fields; add `bool hasLocalToken(const ProviderSettings&) const`. Plants: plant-4613-fr002-token-not-written.patch, plant-4613-fr004-token-kept-on-move.patch
- [ ] T004 [P] [US1] test_ai_account `localTokenStored` in tests/qt/test_ai_account.cpp: in-memory store; save `http://127.0.0.1:1234/v1` with a token: the store holds the trimmed token under `MidiGenesis/compatible-token/127.0.0.1:1234`; the saved settings (serialised with the existing settings writer) contain 0 occurrences of it; saving again with an empty token keeps it
- [ ] T005 [P] [US1] test_local_compatible cases in tests/qt/test_local_compatible.cpp: `tokenWriteRefusals` (a token with "\n", one of 513 characters, and `http://192.168.1.20:1234/v1` are refused with their codes, the old token kept; `https://llm.example.org/v1` stores under `llm.example.org:443`); `tokenOnlyToItsServer` (two stand-in loopback servers on different ports; a token stored for port A: a request to A carries `Authorization: Bearer <token>`, one to B carries no Authorization header); `tokenMasked` (tokens of at least 8 characters, the registry's minimum; `clearSessionSecrets()` first: (a) after `writeCompatibleToken`, `redactSecrets` of a text holding the written token masks it; (b) a second token put into the in-memory store directly and read through `makeCompatibleTokenSource` is masked by `redactSecrets` too; (c) server A's error body quotes the token and the failure text shows it masked. Rows (a) and (b) are the ones the FR-007 plant turns red: row (c) stays green under that plant, because the adapter already scrubs the token it sent, src/qt/llm.cpp:707-708 (reader T1C-R, 2026-12-24)); `detectTokenOnlyItsPort` (a token stored for detection port A; Detect probing ports A and B: the probe of A carries `Authorization: Bearer <token>`, the probe of B none; today's rule, FR-006)

## Phase 4: User Story 2 - remove or move (P2, step A)

**Goal**: FR-004 (without its text). **Independent test**: test_ai_account `localTokenAddressChange`.

- [ ] T006 [P] [US2] test_ai_account `localTokenAddressChange`: a token for `127.0.0.1:1234`; save `http://127.0.0.1:8080/v1` with an empty field: 0 tokens under the old target, none under the new; save `http://127.0.0.1:1234/other` instead: the token stays; Remove local connection removes it (unchanged)

## Phase 5: User Story 3 - no clear-text token off the computer (P1, step A)

- [ ] T007 [US3] Covered by T002 and T005 `tokenWriteRefusals` (the TLS rule on the write itself). In test_ai_account `localTokenStored` add: (a) a save with a `cred.token_invalid` token stores the address, model and context and keeps the old token (only the token is refused); (b) a save of `http://192.168.1.20:1234/v1` with a token is refused as today with `local.endpoint` (src/qt/ai_account.cpp:81-82) before the token is looked at, and nothing is stored

## Phase 6: The page (step B, after the owner's yes)

- [ ] T008 [US1] src/gui/ai_settings_page.cpp/.h: the hidden field `aiLocalToken` (QLineEdit, echo mode Password, the label, accessible name and description of contracts/local-token.md), disabled until a local address is saved, read by `saveLocalConnection` only when typed in, cleared after every Save; Detect never reads it. Plant: plant-4613-fr001-field-echo.patch
- [ ] T009 [US1] src/gui/ai_settings_page.cpp: the stored line (`hasLocalToken`) and the status texts after Save, after an address change and for the two refusal codes, exactly as the contract. Plant: plant-4613-fr005-line-ignores-store.patch
- [ ] T010 [P] [US1] test_ai_settings_page `localTokenField` and `localTokenStoredLine` in tests/gui/test_ai_settings_page.cpp (offscreen): echo mode Password, disabled without an address, cleared after Save, the line says stored after Save and not stored after Remove local connection, the store holds the token
- [ ] T011 docs/guides/ai-composer.md:1097-1100: the field's place (the AI settings page, local server section) and the https rule; check that src/gui/provider_studio.cpp:465 stays true

## Phase 7: Polish

- [ ] T012 Only if the owner declines the texts: instead of T008-T011, docs/guides/ai-composer.md:1097-1100 says the token is read from `MidiGenesis/compatible-token/<host>:<port>` when present and that MidiGenesis has no field to store it, and src/qt/local_detect.cpp (TokenRequired) says the sentence of contracts/local-token.md instead of "Add it in the AI settings."; step A stays
- [ ] T013 Run every plant of the README on a clean build: red on its named test, revert, green; table plant | test | red | log here; logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4613/run-<sha>/
  - Run d6a1b918d7 (2026-12-24, C:/GIT/MidiGenesis-tmp/spec-handover/mg-4613/run-d6a1b918d7/): clean build before and after green
    (clean-before-tests-4613.log, clean-after-tests-4613.log); each plant applied, built, its test run, reverted (summary.tsv).
  | plant | test red | red | log |
  |---|---|---|---|
  | plant-4613-fr002-token-not-written.patch | test_ai_account | yes | run-d6a1b918d7/plant-4613-fr002-token-not-written.test.log |
  | plant-4613-fr004-token-kept-on-move.patch | test_ai_account | yes | run-d6a1b918d7/plant-4613-fr004-token-kept-on-move.test.log |
  | plant-4613-fr003-no-tls-rule.patch | test_local_compatible | yes | run-d6a1b918d7/plant-4613-fr003-no-tls-rule.test.log |
  | plant-4613-fr006-any-host.patch | test_local_compatible | yes | run-d6a1b918d7/plant-4613-fr006-any-host.test.log |
  | plant-4613-fr007-no-mask.patch | test_local_compatible | yes | run-d6a1b918d7/plant-4613-fr007-no-mask.test.log |
  - Open: the five step A plants ran red (table above); fr001 and fr005 belong to step B (T008-T010), which waits for
    the owner's yes, so they are not written.

## Phase 8: One check in every store, the new token first (Session 2026-12-26, step A)

T002-T007 were ticked from the run at d6a1b918d7. Their code changed after it, so they are open again until the logs below
exist. Logs: C:/GIT/MidiGenesis-tmp/mg-4816/logs/. Plants: C:/GIT/MidiGenesis-tmp/mg-4816/plants-4613/ (the five of
step A remade for the new code, and four new ones).

- [ ] T014 [US1] `validateCompatibleToken` ("1..512 characters from `!` to `~`") and `validateStoredSecret(target, secret)` in include/midigenesis/qt/credentials.h and src/qt/credentials.cpp; the three stores (src/qt/credentials.cpp, src/qt/credentials_keychain.cpp, src/qt/credentials_secret_service.cpp) and the stores in memory of tests/qt/test_ai_account.cpp, tests/qt/test_local_compatible.cpp and tests/gui/test_ai_settings_page.cpp use it. Log: 4613-tests.log
- [ ] T015 [US2] src/qt/localserver.cpp `writeCompatibleToken` reads the token back (`cred.write_failed`); src/qt/ai_account.cpp: the new token is stored before any old one is removed; a refusal at another address returns the old settings (`oldConnectionKept`); an old token that stays is named (`tokenLeftFor`). Log: 4613-tests.log
- [ ] T016 [US2] `compatibleTokenTargets` in src/qt/localserver.cpp (localhost, 127.0.0.1, [::1] on one port); `removeLocalConnection` in src/qt/ai_account.cpp deletes each of them and answers "deleted" only when none is left. Log: 4613-tests.log
- [ ] T017 [P] [US1] tests/qt/test_compatible_token.cpp `everyStoreHasTheSameCheck`: the Secret Service and Keychain stores over a backend in memory; the Windows store only with values it refuses before it calls Windows. Log: 4613-tests.log
- [ ] T018 [P] [US2] tests/qt/test_compatible_token.cpp `failedStoreKeepsTheOldToken`, `newTokenIsStoredBeforeTheOldOneGoes`, `namesOfOneServer`, `removeDeletesEveryName`; tests/gui/test_ai_settings_page.cpp `localSaveAndRemove` with all three names (the real page). Log: 4613-tests.log
- [ ] T019 The nine plants red on their named tests, the clean build green before and after. Log: 4613-plants.log

Product callers: the check of the stores and the deletion of all names are used by the settings page today. The save with a
token (T003, T015) has no caller in the product until T008; without the field no person can type a token.

## Dependencies

T001 before T002; T002 before T003 and T005; T003 before T004 and T006. Step B (T008-T011) after the owner's yes and
after T003. T013 last.

## Parallel examples

T004, T005 and T006 are in different test files or cases and can be written first and seen red.

## Implementation strategy

MVP: step A (T001-T007), which makes the stored token safe to write and only to its server. Step B after the yes. One
part per step; the user-path test of step B is test_ai_settings_page `localTokenField` (the real page, offscreen). No
golden song or state changes.

## FR to plant and test

| FR | Plant | Red test |
|---|---|---|
| FR-001 | plant-4613-fr001-field-echo.patch | test_ai_settings_page `localTokenField` |
| FR-002 | plant-4613-fr002-token-not-written.patch | test_ai_account `localTokenStored` |
| FR-003 | plant-4613-fr003-no-tls-rule.patch | test_local_compatible `tokenWriteRefusals` |
| FR-003 (every store) | 4613-key-check-for-tokens.patch, 4613-windows-key-check.patch | test_compatible_token `everyStoreHasTheSameCheck` |
| FR-004 | plant-4613-fr004-token-kept-on-move.patch | test_ai_account `localTokenAddressChange` |
| FR-004 (new one first) | 4613-old-token-first.patch | test_compatible_token `failedStoreKeepsTheOldToken` |
| FR-004 (every name) | 4613-typed-name-only.patch | test_compatible_token `removeDeletesEveryName`, test_ai_settings_page `localSaveAndRemove` |
| FR-005 | plant-4613-fr005-line-ignores-store.patch | test_ai_settings_page `localTokenStoredLine` |
| FR-006 | plant-4613-fr006-any-host.patch (ready) | test_local_compatible `tokenOnlyToItsServer` (Detect: `detectTokenOnlyItsPort`, by the same rule) |
| FR-007 | plant-4613-fr007-no-mask.patch | test_local_compatible `tokenMasked` rows (a) and (b) (row (c) stays green under it: llm.cpp:707-708 scrubs the sent token) |

## Analyze (2026-12-24)

- A1 MEDIUM: T003 said "the result carries" without a type while `updateLocalConnection` returns `Result<ProviderSettings>`;
  a `LocalConnectionSave` overload with the old form kept as a wrapper (fixed).
- A2 MEDIUM: FR-006's "Detect sends none" had no test; `detectSendsNoToken` added to T005 (fixed).
- Coverage: FR-001..FR-007 each have a code task, a test and a plant; SC-001..SC-005 map to T004-T006, T010, T013. No
  constitution conflict (TLS, credential store, masking hold); 0 critical. Step B waits for the owner's yes by design.

Texts waiting for the owner's yes: the eight of contracts/local-token.md. No reply text stored; no resend; no switch.
