# Implementation Plan: Destination allowlist judged at send time, every tool round (MG-2335)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Every provider adapter copies `NetworkSettings` into its config when it is built (`claudeConfigFrom` and
`localConfigFrom` in src/qt/providersettings.cpp:279/293, `c.network = net`) and hands that copy to the guarded
transport (`hr.network = cfg_.network` in src/qt/claude.cpp:297, src/qt/llm.cpp:611, src/qt/claude_batch.cpp:114,
src/qt/localserver.cpp:68). `guardedPostJson` (src/qt/llm.cpp:309) judges the request with `evaluateEndpoint(r.url,
r.network)` at line 321 and judges a 3xx target with the same copy in `judgeRedirect` (llm.cpp:286). This feature adds
an optional live settings source: `NetworkSettingsSource` in netpolicy.h, a pure combiner
`evaluateAtSendTime(url, setup, live)` in netpolicy.cpp, and a `liveNetwork` field on `GuardedHttpRequest`,
`ClaudeConfig`, `LlmEndpointConfig` and `ProviderChainOptions`. `guardedPostJson` and `judgeRedirect` use the combiner;
each adapter copies its config's source into the request. The tool loop (src/ai/provider/toolloop.cpp:109-114) already
returns at the first failed round, so every round goes through the transport check and a refusal or `net.redirect`
ends the loop; no change is needed there. Without a source nothing changes (old route).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: Qt 6 Core/Network in mg_qtsupport only (`include/midigenesis/qt/netpolicy.h`,
`src/qt/netpolicy.cpp`, `include/midigenesis/qt/llm.h`, `src/qt/llm.cpp`, `include/midigenesis/qt/claude.h`,
`src/qt/claude.cpp`, `src/qt/claude_batch.cpp`, `src/qt/localserver.cpp`, `include/midigenesis/qt/provider_factory.h`,
`src/qt/provider_factory.cpp`, `src/qt/providersettings.cpp`); mg_core untouched
**Storage**: none new; the live source reads the existing per-user QSettings keys `network/mode`, `network/allowlist`,
`network/localProfiles` through `loadNetworkSettings` (netpolicy.cpp:171)
**Testing**: new QtTest `tests/qt/test_mg2335_tool_time_allowlist.cpp` (globbed by tests/qt/CMakeLists.txt:38) and the
alias `backlog.r8_062.ac01` registered next to `backlog.r8_048.ac01` in tests/qt/CMakeLists.txt; regression:
`test_netpolicy`, `test_endpoint_policy`, `test_llm_client`, `test_provider_local` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core; this change is in the optional Qt service layer
**Performance Goals**: one QSettings read and one pure policy evaluation per request (sub-millisecond)
**Constraints**: no DNS lookup and no I/O in the combiner; no outbound connection in tests (stand-in QTcpServer on
127.0.0.1, planted resolver, planted source); never reads credentials
**Scale/Scope**: about 60 lines of product code over 9 files, one test file of about 300 lines

## Constitution Check

- I/II Qt-free, offline core: everything is in mg_qtsupport; mg_core untouched; offline stays the default and an
  unreadable live source is offline. PASS
- III Safe optional integrations: the live check can only narrow (both decisions must allow); no resend, no switch,
  no silent fallback. PASS
- V Proportionate verification: one focused QtTest plus the existing networking tests as regression; a planted revert
  (live source ignored) must make it fail. PASS
- VI Honest results: stand-in servers and planted resolvers only; mocks never count as real models. PASS
- VII Privacy: the source reads only the network settings keys; refusal texts use `hostAndPort` (no user info). PASS

Post-design re-check: PASS (no new dependency, no new stored data, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/2335-mg-2335-extends-mg-139-provider-networking-policy/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/tool-time-policy.md
└── checklists/requirements.md, checklists/tool-time-policy.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/netpolicy.h        # NetworkSettingsSource, perUserNetworkSettingsSource(), evaluateAtSendTime(),
                                          # PolicyDecision.toolTime
src/qt/netpolicy.cpp                      # the combiner and the per-user source
include/midigenesis/qt/llm.h              # GuardedHttpRequest.liveNetwork; LlmEndpointConfig.liveNetwork   [SHARED with MG-2334]
src/qt/llm.cpp                            # guardedPostJson line 321 and judgeRedirect use the combiner;
                                          # OpenAiCompatibleProvider::sendOnce copies liveNetwork            [SHARED with MG-2334]
include/midigenesis/qt/claude.h, src/qt/claude.cpp, src/qt/claude_batch.cpp   # ClaudeConfig.liveNetwork, copied into hr
src/qt/localserver.cpp                    # model listing copies liveNetwork                                  [SHARED with MG-2334]
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp        # ProviderChainOptions.liveNetwork
src/qt/providersettings.cpp               # no change (callers set the source); listed for review only
tests/qt/test_mg2335_tool_time_allowlist.cpp, tests/qt/CMakeLists.txt         # backlog.r8_062.ac01
```

**Structure Decision**: extend the existing policy module and transport; no new library, no new module.

### Shared files with MG-2334

MG-2334 (consent and checked address for a non-loopback local provider) edits the same transport: `llm.h`
(`GuardedHttpRequest`, `LlmEndpointConfig`), `llm.cpp` (`guardedPostJson`, `sendOnce`) and `localserver.cpp`, and adds
its own pure helpers (`isPrivateLanHost`, `sameOrigin`) to `netpolicy.h`/`netpolicy.cpp`. The two
features stay separate:

- MG-2335 adds only `liveNetwork` fields and replaces the two `evaluateEndpoint(..., r.network)` calls in
  `guardedPostJson`/`judgeRedirect` with `evaluateAtSendTime`.
- MG-2334 adds only its own checked-address field and a comparison placed after the policy and resolved-address steps.
- Separate test files (`test_mg2335_tool_time_allowlist.cpp` and MG-2334's own) and separate test names
  (`backlog.r8_062.*` and `backlog.r8_061.*`). Whichever lands second merges main first and keeps both fields.

## Splits

- GUI split (studio window slot, new id): pass `perUserNetworkSettingsSource()` from the studio window's provider
  set-up (src/gui/panels.cpp:912, src/gui/ai_connection.cpp, src/gui/mainwindow.cpp) and show "network settings
  changed after the work started" in the status line.
- Not in scope: `ClaudeConnectService` (src/qt/claude_connect_service.cpp:54) builds its own one-shot connect-check
  settings per person action; it keeps them. Connection pinning to the checked address is MG-3906.

## Complexity Tracking

None.

## Results (2026-12-22, slot 1, feat/r7-g010-privacy)

Built (Release, mg_qt_tests). Targeted run: backlog.r8_062.ac01, test_mg2335_tool_time_allowlist, test_netpolicy, test_endpoint_policy, test_llm_client, test_provider_local, governance.interface_index and governance.r6_test_honesty all pass (part of 18/18); existing networking tests unchanged (SC-004). The planted revert slot fails as required. No dropped-test rows (Qt alias). Only a loopback QTcpServer stand-in is used.

### Converge table (read 2026-12-22, slot 1; tests from the 18/18 Qt run)

Test file: tests/qt/test_mg2335_tool_time_allowlist.cpp (TT below).

| Item | Met by | Verdict |
|---|---|---|
| FR-001 | src/qt/netpolicy.cpp:245-254 evaluateAtSendTime; src/qt/llm.cpp:322 | met |
| FR-002 | netpolicy.cpp:249-253 (live code, "network settings changed after the work started"; set-up refusal returned first); TT offlineBetweenRounds, widerLiveAdmitsNothing | met |
| FR-003 | code copies the source on every route: src/qt/claude.cpp:298, claude_batch.cpp:115, llm.cpp:621 (chat and tool rounds), localserver.cpp:69 (model listing) | partial: TT drives compatible chat and tool rounds only; Claude messages, Claude batch, model listing and permitted retries are wired but not tested |
| FR-004 | TT offlineBetweenRounds, noResendNoSwitch (no resend, no other route) | met |
| FR-005 | the live check reuses evaluateEndpoint (netpolicy.cpp:250); TT lookalikeTableAtToolTime | met |
| FR-006 | llm.cpp:292 judges the redirect target with both settings; TT redirectInRoundTwoEndsLoop | met |
| FR-007 | netpolicy.cpp:240 (unreadable gives nullopt) and :248 (nullopt gives default offline settings); TT unreadableLiveIsOffline | met |
| FR-008 | netpolicy.cpp:247 (no source gives the set-up decision); TT bothAllowIsOldBehaviour; test_netpolicy, test_endpoint_policy, test_llm_client, test_provider_local unchanged | met |
| FR-009 | perUserNetworkSettingsSource reads only the per-user settings file (netpolicy.cpp:237-242); TT credentialsNeverInReason | met |
| FR-011 | live() called once per decision (netpolicy.cpp:248), never cached; set-up, then live, then the guard in guardedPostJson | met |
| FR-012 | src/qt/provider_factory.cpp:317-319 option; TT chainOptionReachesTransport | met as specified. Usage gap: no product caller supplies it (src/gui/ai_connection.cpp:270-288 and mainwindow.cpp build chains without liveNetwork), so a person who switches to offline during a studio tool loop is still judged only by the set-up copy |
| FR-010 | 127.0.0.1 stand-ins, MG_NO_LIVE_CALLS | met |
| SC-001 | TT offline/allowlist/port/profile BetweenRounds | met |
| SC-002 | TT lookalikeTableAtToolTime (10+ rows) | met |
| SC-003 | TT redirectInRoundTwoEndsLoop | met |
| SC-004 | MG-139/MG-170 tests pass unchanged | met |
| SC-005 | TT revertIgnoresLive | met |
| US1 AC1-AC3 | offlineBetweenRounds; allowlist/port/profile BetweenRounds; noResendNoSwitch | met |
| US2 AC1-AC2 | widerLiveAdmitsNothing; bothAllowIsOldBehaviour | met |
| US3 AC1-AC2 | redirectInRoundTwoEndsLoop; lookalikeTableAtToolTime | met |

Gaps to carry (new ids): the studio supplying perUserNetworkSettingsSource() to its chains (GUI split, slot 8); tests for the Claude, batch, listing and retry routes.
