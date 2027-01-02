# Quickstart: MG-4613

Build (lead or integration builder): agent Ninja Release, through the build token. Tests:
`ctest --preset agent-ninja-release -R "^(test_compatible_token|test_local_compatible|test_ai_account|test_ai_settings_page)$" -j 8 --timeout 900`
(Qt tests offscreen; in-memory store; stand-in loopback server; no network).

| Scenario | Test | Expected | Plant (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4613/) |
|---|---|---|---|
| FR-002 token written under the target | test_ai_account `localTokenStored` | store holds it under `.../127.0.0.1:1234`; settings hold none | `plant-4613-fr002-token-not-written.patch` (the write is skipped; AC-1's named plant) |
| FR-003 invalid and plain-http refused | test_local_compatible `tokenWriteRefusals` | `cred.token_invalid`, `cred.token_needs_tls`, old kept | `plant-4613-fr003-no-tls-rule.patch` (the TLS rule removed) |
| FR-004 host or port change removes the old token | test_ai_account `localTokenAddressChange` | 0 tokens under the old target | `plant-4613-fr004-token-kept-on-move.patch` (the remove skipped) |
| FR-003 every store has the token's check | test_compatible_token `everyStoreHasTheSameCheck` | 1 and 512 characters stored and read back, 513 and a space refused, a 6-character key refused | `4613-key-check-for-tokens.patch`; Windows' store: `4613-windows-key-check.patch` |
| FR-004 a failed store keeps the old token | test_compatible_token `failedStoreKeepsTheOldToken` | old token and address as before, for a refusing, a losing store and a bad token | `4613-old-token-first.patch` |
| FR-004 Remove takes all three names | test_compatible_token `removeDeletesEveryName`, test_ai_settings_page `localSaveAndRemove` | no token left on that port | `4613-typed-name-only.patch` |
| FR-006 sent only to that server | test_local_compatible `tokenOnlyToItsServer` | the stand-in on the saved port sees the header; one on another port does not | `plant-4613-fr006-any-host.patch` (the target ignores the port) |
| FR-007 masked | test_local_compatible `tokenMasked` | a server error quoting the token shows it masked | `plant-4613-fr007-no-mask.patch` (no registerSessionSecret) |
| FR-001 hidden field (step B) | test_ai_settings_page `localTokenField` | echo mode Password, cleared after Save, disabled without an address | `plant-4613-fr001-field-echo.patch` (echo mode Normal) |
| FR-005 stored line (step B) | test_ai_settings_page `localTokenStoredLine` | says stored after Save, not stored after Remove | `plant-4613-fr005-line-ignores-store.patch` (the line reads a constant) |
| Guide (no FR) | by reading | names the page and the https rule | none: documentation only |
