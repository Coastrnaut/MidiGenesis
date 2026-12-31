# Tasks: Consent for a model server on another computer, and the checked address (MG-2334)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/local-network-consent.md

**Test regex (targeted run)**: `^(backlog\.r8_061\.ac0[12]|test_mg2334_local_network_consent|test_consent|test_consent_gate|test_fault_consent_race|test_netpolicy|test_provider_local|test_llm_client|core\.consent_policy_table|governance\.(interface_index|r6_test_honesty))$`

Tests are requested by the spec (AC-1/AC-2 name `backlog.r8_061.ac01`/`ac02`). One QtTest program holds every case.

**Shared with MG-2335**: include/midigenesis/qt/netpolicy.h, src/qt/netpolicy.cpp, include/midigenesis/qt/llm.h,
src/qt/llm.cpp, src/qt/localserver.cpp. Touch only the `checkedOrigin` fields, `isPrivateLanHost`, `sameOrigin` and the
one comparison named below; merge main first if MG-2335 has landed.

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2334-mg-2334-extends-mg-139-provider-networking-policy-privacy-provider-c/RESUME.md

## Phase 2: Foundational

- [X] T002 Add `bool isPrivateLanHost(const QString& url);` (true only for a canonical IP literal host in 10/8, 172.16/12, 192.168/16 or fc00::/7, the existing `isPrivateLanLiteral` rule; no lookup) and `bool sameOrigin(const QString& a, const QString& b);` (scheme case-insensitive, host lower case without trailing dot and brackets, effective port 80/443 default; path, query and user info ignored) to include/midigenesis/qt/netpolicy.h and src/qt/netpolicy.cpp
- [X] T003 Add `inline constexpr int kLanConsentTextVersion = 3;` after `kLocalConsentTextVersion` in include/midigenesis/workspace/consent_store.h, extending the comment: local-network servers (MG-2334) name another computer and unencrypted transport; grants under 1 or 2 are asked for again

## Phase 3: User Story 1 - consent that says the server is another computer (P1)

**Independent test**: `backlog.r8_061.ac01` (slots `lanConsentTexts`, `lanTextVersionAsksAgain`, `lanNeedsConsentEveryPolicy`, `loopbackAndClaudeUnchanged`, `publicCompatibleKeepsCloudText`)

- [X] T004 [US1] Add `bool otherComputer = false;` and `bool unencrypted = false;` ("not part of the consent key") to `ConsentRequest` in include/midigenesis/qt/consent.h; in src/qt/consent.cpp `describeConsentRequest` append after the Destination line `Where: another computer on your local network (<host:port>)` when `otherComputer`, and `Sent unencrypted over your local network: other devices on it could read it.` when `unencrypted`; `consentKey` unchanged
- [X] T005 [US1] Add `QString lanServerLogNoteText();` to include/midigenesis/qt/lmstudio_log.h and src/qt/lmstudio_log.cpp returning "The server on that computer may keep its own prompt log; MidiGenesis cannot check its settings." (no probe)
- [X] T006 [US1] In src/qt/providersettings.cpp `consentRequestFor` (line 315) add the branch `!claude && isPrivateLanHost(base)`: `otherComputer = true`, `unencrypted = scheme is http`, `dataCategories = localServerDataCategories()`, `textVersion = mg::ws::kLanConsentTextVersion`, `localServerLogNote = lanServerLogNoteText()`; loopback and every other destination unchanged
- [X] T007 [US1] Create tests/qt/test_mg2334_local_network_consent.cpp (QtTest; temporary consent store via an explicit settings file in a QTemporaryDir; `qputenv("MG_NO_LIVE_CALLS","1")` in `initTestCase`): `lanConsentTexts` (profile `http://192.168.77.5:1234/v1`: destination `http://192.168.77.5:1234`, both flags, the two description lines, categories equal `localServerDataCategories()`, version 3, note equals `lanServerLogNoteText()`; no `user`/`pw` from a URL); `lanTextVersionAsksAgain` (a version-1 persistent grant for the same key gives `ConsentScope::None` for the version-3 request); `lanNeedsConsentEveryPolicy` (no grant, LocalOnly with that profile, `LoopbackConsent::Exempt` and `Require`: chat via `OpenAiCompatibleProvider::send`, model listing via src/qt/localserver.cpp and one `runToolLoop` round each fail with `consent.required` and `transportCounters().networkObjects` is unchanged); `loopbackAndClaudeUnchanged` (requests for `http://127.0.0.1:1234/v1` and the Claude API equal the MG-1196 output field by field); `publicCompatibleKeepsCloudText` (`https://llm.example.test/v1`: flags false, version 1, default categories)

## Phase 4: User Story 2 - a request goes only to the checked address (P1)

**Independent test**: `backlog.r8_061.ac02` (slots `mismatchRefused`, `equalPassesToGuard`, `originTable`, `factoryMismatchRefused`, `factorySetsCheckedOrigin`, `redirectNeverFollowed`)

- [X] T008 [US2] Add `QString checkedOrigin;` ("empty = no check (old route)") to `GuardedHttpRequest` and `LlmEndpointConfig` in include/midigenesis/qt/llm.h
- [X] T009 [US2] In src/qt/llm.cpp `guardedPostJson`, immediately after the policy decision (line 321-322, after MG-2335's combined decision if it has landed) and before `refuseLiveCall` and the resolver: if `!r.checkedOrigin.isEmpty() && !sameOrigin(r.checkedOrigin, out.decision.url.toString())` set `allowed = false`, code `net.unchecked_destination`, reason "the request would go to <hostAndPort(url)>, but consent was given for <hostAndPort(checked)>; nothing was sent"; make `transportFailure` map the code to `FailureKind::PolicyRefused`
- [X] T010 [US2] Copy the field: `hr.checkedOrigin = cfg_.checkedOrigin;` in `OpenAiCompatibleProvider::sendOnce` (src/qt/llm.cpp, beside `hr.network` at line 611) and in the model listing (src/qt/localserver.cpp, beside line 68)
- [X] T011 [US2] In src/qt/provider_factory.cpp after the `factory.consent_incomplete` check (line 267): when `o.consentStore && o.local`, refuse with `factory.consent_destination_mismatch` ("the consent was asked for another address than the provider would use; nothing was built") if `!sameOrigin(o.consentRequest->destination, o.local->baseUrl)`, else set `o.local->checkedOrigin = o.consentRequest->destination` when empty
- [X] T012 [US2] Slots in tests/qt/test_mg2334_local_network_consent.cpp: `mismatchRefused` (profiles 192.168.77.5:1234 and 192.168.77.6:1234 approved, grant for .5, config URL .6, `checkedOrigin` .5 → `net.unchecked_destination`, reason names both host:port and "nothing was sent", networkObjects unchanged, `requestLeft()` false); `equalPassesToGuard` (equal → `provider.live_refused`, networkObjects unchanged); `originTable` (at least 6 pairs: host, port, scheme, IPv6 `[fd00::5]` vs `fd00::5`, trailing dot, upper case; mismatches refused, equal forms admitted by `sameOrigin`); `factoryMismatchRefused` and `factorySetsCheckedOrigin` (ProviderFactory with a ConsentStore and a request for .5 and a local config .6 → `factory.consent_destination_mismatch`; for .5 the built chain's config carries `checkedOrigin`); `redirectNeverFollowed` (loopback stand-in on 127.0.0.1 with `checkedOrigin` equal to it answers 307 to another port → `net.redirect`, the other port is never connected)

## Phase 5: Polish and cross-cutting

- [X] T013 Planted revert slot `revertFails` in tests/qt/test_mg2334_local_network_consent.cpp: build the request the MG-139 way (cloud texts, version 1, no flags) and a request without `checkedOrigin`, and assert that the AC-1 statement checks and the AC-2 mismatch refusal would then fail (SC-005)
- [X] T014 Register aliases in tests/qt/CMakeLists.txt next to `backlog.r8_048.ac01`, comment "MG-2334 (R8-061, extends MG-139)": `backlog.r8_061.ac01` = `mg_qt_tests test_mg2334_local_network_consent lanConsentTexts lanTextVersionAsksAgain lanNeedsConsentEveryPolicy loopbackAndClaudeUnchanged publicCompatibleKeepsCloudText revertFails` and `backlog.r8_061.ac02` = `mg_qt_tests test_mg2334_local_network_consent mismatchRefused equalPassesToGuard originTable factoryMismatchRefused factorySetsCheckedOrigin redirectNeverFollowed revertFails`, TIMEOUT 300 and the offscreen ENVIRONMENT; re-run `cmake --preset windows-msvc-ninja`
- [X] T015 If the gate's core filter drops the new tests, add sorted rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv; run `governance.interface_index` (no new interface expected) and `governance.r6_test_honesty`
- [X] T016 Run the targeted regex through the test token; confirm the existing consent and networking tests pass unchanged (SC-004); tick tasks and update RESUME.md

## Dependencies

- T002, T003 → US1 and US2. T004-T006 before T007 passes; T008-T011 before T012 passes. US1 and US2 are independent.

## Parallel examples

- T004/T005 (consent.h/.cpp, lmstudio_log) in parallel with T008/T010 (llm.h, localserver.cpp); T009 after T008.

## Implementation strategy

MVP = US1 (truthful consent text, AC-1), then US2 (checked address, AC-2), then aliases and governance. The consent
dialog warning line and the studio window's embedded-consent wiring are a GUI split (plan §Splits).

## Phase 6: Convergence

- [x] T017 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.r8_061.ac02 no. 1584 and test_mg2334_local_network_consent no. 1518 Passed; which pairs count: amendments/001.md) Extend the originTable slot in tests/qt/test_mg2334_local_network_consent.cpp to at least 6 mismatched pairs (host, port, scheme, IPv6 form, trailing dot, case) and drive each through guardedPostJson, asserting net.unchecked_destination and no network object per SC-003 (partial)
