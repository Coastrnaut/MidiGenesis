# Implementation Plan: Consent for a model server on another computer, and the checked address (MG-2334)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

AC-1: `consentRequestFor` (src/qt/providersettings.cpp:315) splits local servers only by `hostIsLoopback(base)`
(line 324): a local-network server gets `defaultDataCategories()`, text version 1 and `localServerLogNoticeText()`
(src/qt/lmstudio_log.cpp:22), which probes LM Studio on this computer. The plan adds a third branch for a local-network server
(host a private-network literal, new pure helper `isPrivateLanHost` in netpolicy.h over the existing
`isPrivateLanLiteral` rule; public allowlisted compatible hosts keep the cloud texts): `localServerDataCategories()`, text version `kLanConsentTextVersion = 3`
(include/midigenesis/workspace/consent_store.h, after `kLocalConsentTextVersion = 2`), a fixed "not checked" log note
(`lanServerLogNoteText()`), and two new non-key fields on `ConsentRequest` (`otherComputer`, `unencrypted`) that
`describeConsentRequest` (src/qt/consent.cpp:32) turns into two lines. Consent is already required for that server under
every policy (`consentRequired(LocalCompatible, remote=true, ...)` in src/ai/consent/consent_policy.cpp:22 and the
adapter check in src/qt/llm.cpp:593, model listing in src/qt/localserver.cpp:59); a test pins that.

AC-2: a new `GuardedHttpRequest.checkedOrigin` (and `LlmEndpointConfig.checkedOrigin`) in include/midigenesis/qt/llm.h.
`guardedPostJson` (src/qt/llm.cpp:309) compares it with the admitted `out.decision.url`, right after the policy decision
(line 321-322) and before the MG-3774 live-call guard and the resolver, refusing with `net.unchecked_destination`.
`OpenAiCompatibleProvider::sendOnce` (llm.cpp:611) and the model listing (localserver.cpp:68) copy the field. The
provider factory (src/qt/provider_factory.cpp, next to `factory.consent_incomplete` at line 267) refuses a consent gate
whose `consentRequest->destination` differs from `origin(o.local->baseUrl)` with `factory.consent_destination_mismatch`
and otherwise sets `o.local->checkedOrigin` to it. Without the field nothing changes.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_qtsupport (`include/midigenesis/qt/consent.h`, `src/qt/consent.cpp`,
`src/qt/providersettings.cpp`, `src/qt/lmstudio_log.cpp`, `include/midigenesis/qt/llm.h`, `src/qt/llm.cpp`,
`src/qt/localserver.cpp`, `src/qt/provider_factory.cpp`); one constant in mg_core's
`include/midigenesis/workspace/consent_store.h` (no Qt, no I/O)
**Storage**: the existing consent store; grants for the new text are written with `text_version` 3 (consent_store.cpp:66
already writes versions above 1); no schema change
**Testing**: new QtTest `tests/qt/test_mg2334_local_network_consent.cpp` (globbed by tests/qt/CMakeLists.txt:38) with
aliases `backlog.r8_061.ac01` (consent text and refusal) and `backlog.r8_061.ac02` (checked address) registered beside
`backlog.r8_048.ac01`; regression `test_consent`, `test_consent_gate`, `test_fault_consent_race`, `test_netpolicy`,
`test_provider_local`, `test_llm_client` and the consent-policy core test `core.consent_policy_table` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core; change in the Qt service layer
**Performance Goals**: one string comparison per request
**Constraints**: no request to a private address ever leaves the test machine: the test sets `MG_NO_LIVE_CALLS=1`, so an
admitted request to 192.168.77.5 stops at `provider.live_refused` before any socket; the consent store lives in a
temporary file (`MIDIGENESIS_CONSENT_STORE` or an explicit settings file); no credentials
**Scale/Scope**: about 80 lines of product code over 8 files; one test file of about 300 lines

## Constitution Check

- I/II Qt-free, offline core: only a constant in mg_core; all logic in mg_qtsupport. PASS
- III Safe optional integrations: consent stays required, the address check can only refuse; no resend, no switch. PASS
- V Proportionate verification: one QtTest, existing consent and policy tests as regression, planted revert. PASS
- VI Honest results: no real server contacted; the live-call guard stops admitted requests. PASS
- VII Privacy: consent texts and refusals use host:port only; no prompt, credential or URL user info. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2334-mg-2334-extends-mg-139-provider-networking-policy-privacy-provider-c/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/local-network-consent.md
└── checklists/requirements.md, checklists/local-network-consent.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/consent_store.h   # kLanConsentTextVersion = 3
include/midigenesis/qt/consent.h, src/qt/consent.cpp      # ConsentRequest.otherComputer/unencrypted; describeConsentRequest lines
src/qt/providersettings.cpp           # consentRequestFor third branch (declaration in include/midigenesis/qt/providersettings.h unchanged)
src/qt/lmstudio_log.cpp, include/midigenesis/qt/lmstudio_log.h            # lanServerLogNoteText()
include/midigenesis/qt/netpolicy.h, src/qt/netpolicy.cpp   # isPrivateLanHost(), sameOrigin() (pure)   [SHARED file with MG-2335, separate functions]
include/midigenesis/qt/llm.h          # GuardedHttpRequest.checkedOrigin, LlmEndpointConfig.checkedOrigin   [SHARED with MG-2335]
src/qt/llm.cpp                        # guardedPostJson address check; sendOnce copies the field          [SHARED with MG-2335]
src/qt/localserver.cpp                # model listing copies the field                                    [SHARED with MG-2335]
src/qt/provider_factory.cpp           # factory.consent_destination_mismatch; sets checkedOrigin
tests/qt/test_mg2334_local_network_consent.cpp, tests/qt/CMakeLists.txt  # backlog.r8_061.ac01/ac02
```

**Structure Decision**: extend the existing consent and transport code; no new module.

### Shared files with MG-2335

MG-2335 (destination allowlist judged at send time) edits `llm.h`, `llm.cpp` (`guardedPostJson`, `judgeRedirect`,
`sendOnce`) and `localserver.cpp`. Separation:

- MG-2334 adds only `checkedOrigin` fields and one comparison placed immediately after the policy decision in
  `guardedPostJson` (after MG-2335's combined decision when that has landed) and before the live-call guard.
- MG-2335 adds only `liveNetwork` fields and the `evaluateAtSendTime` calls.
- Separate test files and names (`backlog.r8_061.*` here, `backlog.r8_062.*` there). The second to land merges main
  first and keeps both fields; neither changes the other's refusal codes.

## Splits

- GUI split (studio window slot, new id): the consent dialog (src/gui/consentdialog.cpp) shows a distinct warning line
  for "another computer, unencrypted"; the window's embedded consent path (src/gui/mainwindow.cpp:1784
  `localConsentRequest`, src/gui/provider_studio.cpp) sets `LlmEndpointConfig::checkedOrigin` from the request it asked
  for.
- Not here: pinning a resolved host name to its checked address (MG-3906).

## Complexity Tracking

None.

## Results (2026-12-22, slot 1, feat/r7-g010-privacy)

Built (Release, mg_qt_tests). Targeted run: backlog.r8_061.ac01/ac02, test_mg2334_local_network_consent, test_consent, test_consent_gate, test_fault_consent_race, test_netpolicy, test_provider_local, test_llm_client, core.consent_policy_table, governance.interface_index and governance.r6_test_honesty all pass (part of 18/18). The planted revert slot fails as required. No dropped-test rows: Qt aliases are outside the core-step filter (governance.gate_core_step_dropped_list passes). Nothing was sent; the stand-in server is loopback only.

### Converge table (read 2026-12-22, slot 1; tests from the 18/18 Qt run)

| Item | Met by | Verdict |
|---|---|---|
| FR-001 | src/qt/providersettings.cpp:333-338 (otherComputer, unencrypted); src/qt/consent.cpp:34-36 texts; tests/qt/test_mg2334_local_network_consent.cpp lanConsentTexts | met for IP literals. Usage gap: a LAN box named by host name (`lan-box.local`, tests/qt/test_mg2334_local_network_consent.cpp:213 asserts false) gets the cloud text, as FR-001's IP-literal scope says; a person who names the server gets no "another computer" wording |
| FR-002 | providersettings.cpp:338 lanServerLogNoteText; src/qt/lmstudio_log.cpp:22; lanConsentTexts (categories, note) | met |
| FR-003 | include/midigenesis/workspace/consent_store.h:42 (version 3); lanTextVersionAsksAgain | met |
| FR-004 | src/qt/llm.cpp:603, src/qt/localserver.cpp:61; lanNeedsConsentEveryPolicy (chat, listing, tool loop, both policies, 0 network objects) | met |
| FR-005 | src/qt/llm.cpp:325-329; mismatchRefused, equalPassesToGuard | met |
| FR-006 | src/qt/provider_factory.cpp:272-274; factoryMismatchRefused, factorySetsCheckedOrigin; real callers src/gui/ai_connection.cpp:284-287 and mainwindow.cpp set consentStore and consentRequest, so the check is live in the studio | met |
| FR-007 | empty checkedOrigin skips the check (llm.cpp:325); loopbackAndClaudeUnchanged, publicCompatibleKeepsCloudText; test_netpolicy, test_consent*, test_provider_local unchanged | met |
| FR-008 | lanConsentTexts (URL user and password absent); refusal names host:port only (llm.cpp:329) | met |
| FR-009 | stand-ins on 127.0.0.1 (MockHttpServer), MG_NO_LIVE_CALLS guard | met |
| SC-001 | lanConsentTexts | met |
| SC-002 | lanNeedsConsentEveryPolicy (networkObjects unchanged) | met |
| SC-003 | originTable (9 rows: 3 mismatches host/port/scheme, 6 equal pairs incl. IPv6 case, trailing dot, case); only mismatchRefused drives the send path | partial: fewer than 6 mismatched pairs, and the table checks sameOrigin, not the refusal code on each pair |
| SC-004 | test_consent, test_consent_gate, test_fault_consent_race, test_netpolicy, test_provider_local, test_llm_client, core.consent_policy_table pass | met |
| SC-005 | revertFails | met |
| US1 AC1-AC4 | lanConsentTexts; lanNeedsConsentEveryPolicy; lanTextVersionAsksAgain; loopbackAndClaudeUnchanged | met |
| US2 AC1-AC4 | mismatchRefused; equalPassesToGuard; factoryMismatchRefused; redirectNeverFollowed | met |

Gaps to carry (new ids, not a reopen): SC-003 table to 6 mismatched pairs driven through the send path; LAN servers named by host name.
