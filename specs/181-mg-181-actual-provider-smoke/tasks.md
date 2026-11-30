# Tasks: MG-181 Actual provider smoke

**Input**: Design documents from `specs/181-mg-181-actual-provider-smoke/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/provider-smoke.md, quickstart.md

Tests are requested (test-first; spec User Story 3, FR-011). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Add the `mg_provider_smoke` static library, `provider_smoke` executable (not in CTest) and the `test_provider_smoke` link in tests/CMakeLists.txt (plan §Structure)
- [X] T002 [P] Expose `composeArm` and the hashing recorder (preview function, request id, cache tokens) from tests/tools/hybrid_run_lib.h / .cpp without changing MG-128 evidence output (FR-007)

## Phase 2: Foundational

- [X] T003 Add optional `effort` ("low|medium|high|xhigh|max"; empty = not sent) to `ClaudeConfig`, `buildMessagesBody` and the payload preview in include/midigenesis/qt/claude.h, src/qt/claude.cpp, src/qt/payload.cpp; default bodies byte-identical (Research R3)
- [X] T004 [P] Test: effort absent by default, present as `output_config.effort` (merged with `format`) when set, invalid effort refused before sending, preview equals body, in tests/qt/test_claude_messages.cpp

## Phase 3: User Story 3 - Guard rails proven without any network (P1)

**Independent test**: `ctest -R provider_smoke` on loopback mocks.

- [X] T005 [US3] Write tests/qt/test_provider_smoke.cpp first (red phase; log to .autonomy/evidence/MG-181/red-phase.log): approved model ids (`claude-opus-5-5`, dated snapshot) and refusals (FR-004, FR-012); endpoint gate refuses `http://api.anthropic.com`, `https://evil.example.com`, `https://api.anthropic.com:8443`, loopback without the test flag, before any directory or request (FR-002); scope guard refuses a second listing and a third plan request and everything after close, with zero extra mock requests (FR-005); output cap above 2048 refused (FR-005); full mock run accepted with exactly 3 requests in order (listing, plan) and no key/e-mail in any file even when the mock echoes the key in an error (FR-001, FR-009, SC-003); unlisted approved model blocks with only the listing sent (US1-AS2); 401 on the plan recorded as typed failure without retry or account switch (FR-010); repair path uses exactly 2 plan requests (FR-005)
- [X] T006 [US3] Implement `isApprovedClaudeModelId`, `validateClaudeBase`, `claudeNetworkSettings`, `ScopeGuard`, `ScopedProvider`, `scanForSecrets` in tests/tools/provider_smoke_lib.h / .cpp (contract)

## Phase 4: User Story 1 - One approved real Claude plan request (P1)

- [X] T007 [US1] Implement `listClaudeModels` (one guarded GET `/v1/models?limit=100`, Bearer key, `anthropic-version`, ids, `has_more`, request id, typed failure via `parseMessagesError`) in tests/tools/provider_smoke_lib.cpp (FR-004, Research R2)
- [X] T008 [US1] Implement the Claude section of `runSmoke`: key file via `mg::qt::loadKeyFile` (account 1, session secret registered, Credential Manager never consulted), consent session grant for (host, claude, model), chain recorder -> audit -> privacy -> budget (2 requests, 0 retries) -> consent gate -> scope guard -> adapter, `planWithStructuredFallback` with 2 attempts, guard closed afterwards, compose arm, offline replay check, plain audit file, cost "price not configured" (FR-001..FR-007, FR-013, FR-014)
- [X] T009 [US1] Implement evidence JSON + summary.md writer refusing to write any file containing a secret, then scan of the run directory (FR-009, SC-003) in tests/tools/provider_smoke_lib.cpp
- [X] T010 [US1] Implement the console entry point tests/tools/provider_smoke.cpp (contract CLI, exit codes, masked key only on the console)

## Phase 5: User Story 2 - Local Qwen side by side (P2)

- [X] T011 [US2] Implement the local section (loopback gate, listing, MG-128 settings, same brief and seed, same recorder/audit chain) and the baseline arm in tests/tools/provider_smoke_lib.cpp (FR-008, FR-015)
- [X] T012 [US2] Test: local section accepted on a mock, local outage blocks only the local section (FR-015) in tests/qt/test_provider_smoke.cpp

## Phase 6: Polish and evidence

- [X] T013 Document "Real provider smoke (MG-181)" in docs/guides/provider-operations.md
- [X] T014 Build Debug and Release (/W4 /WX), run full `ctest --preset windows-msvc-release` and `ctest --preset windows-msvc-core-debug`; logs to .autonomy/evidence/MG-181/
- [X] T015 Run provider_smoke once for real; evidence under .autonomy/evidence/MG-181/real-smoke/<UTC>/; verify scan clean, `cmdkey /list` has no test targets, no leftover processes (SC-001..SC-003)

## Dependencies

T001-T002 -> T003-T004 -> T005 (red) -> T006 -> T007-T010 -> T011-T012 -> T013 -> T014 -> T015.
US3 guard rails precede the real run of US1/US2.

## Parallel opportunities

T002 with T003; T004 with T005 (different files).

## Implementation strategy

MVP = US3 + US1 (guarded Claude smoke); US2 adds the local column; the real run happens once, last.

## Phase 7: Convergence

- [X] T016 Count the local model listing in the local section's requests-sent figure in tests/tools/provider_smoke_lib.cpp, with a test assertion in tests/qt/test_provider_smoke.cpp, per FR-009 (partial)
- [X] T017 Record whether reasoning tokens were reported (Claude reports none separately) and show "not reported" instead of 0 in tests/tools/provider_smoke_lib.cpp, per FR-009 (partial)
