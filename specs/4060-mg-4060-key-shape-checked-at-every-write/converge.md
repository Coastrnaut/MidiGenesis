# Converge: MG-4060 (2026-12-22, batch P, by reading)

Outcome: no gap. Checked 10 FR, 5 SC and US1-US3 against the code and the four test programs, by reading. Tests:
tests/core_standalone/claude_key_shape_check.cpp (core), tests/qt/claude_key_writes_check.cpp (qt),
tests/gui/claude_key_routes_check.cpp (gui), tests/cli/studio/keys/key_shape_commands_check.cpp (cli); the values in
tests/support/wrong_claude_keys.h. Runs and plants in plan.md Results.

| Item | Met by (code) | Test | Gap |
|------|---------------|------|-----|
| FR-001 | src/ai/provider/claude_connect.cpp:135-149 `validateClaudeKey`; key_ring.cpp:75 and keyfile.cpp:73 call it; credentials.cpp:35 `validateClaudeApiKey` | core `shape()` :55-100 every validator against the 16 values; `sources()` :130-148 | none |
| FR-002 | credentials.cpp:45 `writeClaudeKey` (check first); used at ai_account.cpp:35, panels.cpp:1123, key_ring_vault.cpp:18, claude_connect_service.cpp:127, providersettings.cpp:222; the one restore claude_connect_service.cpp:211 | core `sources()` (us1_no_write_around): a store write around the step fails; qt `writeRoutesRefuse` :137-157 | none |
| FR-003 | key ring and key file through FR-001 | cli key_shape_commands_check.cpp:80-110 (`keys add`, `keys import`); core `shape()` key file save and load | none |
| FR-004 | refusal before any write | qt :192 key file bytes; gui :173, :220 settings file and key ring ledger bytes; cli :107 ledger bytes | none |
| FR-005 | claude_connect.cpp:139-148 one message per reason, no value | core :63, :72; qt :89, :177, :232; gui :129, :158, :169, :192, :217, :261; cli :96, :105 (`holdsPartOf`, 8 characters) | none |
| FR-006 | credentials.cpp:54-60 `readClaudeKey`, :121, :125 `makeCredentialSource`; key_ring_vault.cpp:49 | qt `storedValueIsNeverSent` :197-260 (0 requests to the scripted server, plant counted at :251-258) | none |
| FR-007 | panels.cpp:1115-1120 `storedKeyProblem`; ai_connection.cpp:278-282 "not a usable Claude key"; ai_account.cpp:27, 39 | gui `storedValueIsNamed` :225-265 | none |
| FR-008 | claude_connect.cpp:97 host list with anthropic.com, claude.com, platform.claude.com | wrong_claude_keys.h:31-32; provider_key_guard_check.cpp:85-86; core :76 every validator gives cred.web_address | none |
| FR-009 | credentials.cpp:24-28 the compatible-server token keeps `validateApiKey` | qt `tokensAndRollback` :261-282 | none |
| FR-010 | claude_connect.cpp:139-142 cred.empty, too_short, too_long, bad_chars kept; :144, :146 the two new codes | core `shape()` limits 20 and 512 and the codes | none |
| SC-001 | as FR-002/004 | qt :137-157, gui, cli: 0 writes, old key kept, for 16 values | none |
| SC-002 | as FR-006 | qt :197-260 | none |
| SC-003 | as FR-005 | the `holdsPartOf` checks above | none |
| SC-004 | the length-only plant | core :95 (`plantLengthOnly`), qt :251-258; product plant A fails 11 of 12 (plan.md Results) | none |
| SC-005 | as FR-002/003 | gui `settingsPageReplace` :112, `modelsPanel` :139 (Save key and both account saves), `connectDialog` :180, `keysPanel` :199; cli | none |
| US1 AC1-6 | as FR-002..005 | gui, qt, cli as above | none |
| US2 AC1-5 | as FR-006/007 | qt :197-260 (store, key ring, key file, developer variable); gui :225-265 | none |
| US3 AC1 | as FR-008 | core, provider_key_guard_check.cpp:85-86 | none |
