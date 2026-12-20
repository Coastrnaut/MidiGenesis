# Tasks: Local model call record with context length (MG-1693)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/call-identity-v2.md](contracts/call-identity-v2.md)
**Tests**: requested (SC-003 names `ai.call_identity_context_length`).

## Phase 1: Foundational

- [ ] T001 Add `kCallIdentitySchemaV1` ("mg.provider_call_identity/1"), move `kCallIdentitySchema` to ".../2", add reasons `kContextNotReportedReason` ("the runtime did not report a context length") and `kSchema1ContextReason` ("not recorded by schema 1"), add `RuntimeField contextLength` to `RuntimeIdentity` and `CallIdentityRecord`, and declare `RuntimeIdentity localRuntime(int contextTokens)` in include/midigenesis/ai/call_identity.h
- [ ] T002 Write, read and compare the field in src/ai/provider/call_identity.cpp: writer writes schema 2 with `runtime.context_length`; reader accepts schema 1 (field unavailable, kSchema1ContextReason) and schema 2 (field required; known value "decimal digits, > 0", source must be `settings`); `differingIdentityFields` names `runtime.context_length`; `cloudRuntime()` sets it unavailable with the cloud reason; `resolveCallIdentity` copies it; `localRuntime(n)` gives known(n, "settings") for n > 0, else unavailable(kContextNotReportedReason)

## Phase 2: User Story 1 - the record names the context length (P1)

**Independent test**: `ai.call_identity_context_length`.

- [ ] T003 [US1] Local route uses `mg::ai::localRuntime(o.local->contextTokens)` in `identityResolverFor` in src/qt/provider_factory.cpp
- [ ] T004 [P] [US1] Write tests/ai/identity/context_length_check.cpp: mock local route with 8192 (known, settings), with 0 (unavailable, reason), cloud route (unavailable, cloud reason), all stored and read back through `CallIdentityLog`; a planted schema 1 line reads with the schema 1 reason; damaged schema 2 lines (missing field, value "0", value "abc", source "server") are bad lines; comparison names `runtime.context_length`; prints "context_length_check: OK"
- [ ] T005 [US1] Register `ai.call_identity_context_length` (PASS_REGULAR_EXPRESSION "context_length_check: OK", LABELS ai) in tests/ai/identity/identity.cmake (covered by the existing honesty entry "test-runners" for mg_core_tests.exe) and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv (the core filter drops it like ai.call_identity)

## Phase 3: Polish

- [ ] T006 Regenerate the interface index for the schema literal (tests/resources/generated/reference/interfaces/interface-index.json, `-DMODE=write`, then `-DMODE=check` prints "0 defects")
- [ ] T007 Build and run `ai.call_identity`, `ai.call_identity_context_length` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003, T004 -> T005 -> T006 -> T007.
