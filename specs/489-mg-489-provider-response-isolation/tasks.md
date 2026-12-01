# Tasks: MG-489 Provider response isolation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/isolation.md, quickstart.md
**Tests**: required (constitution V). Record a red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Register S439..S444 and extend S441 to MG-488 (docs/research/sources.json, docs/research/source-register.md), and write docs/round3/research/mg-489-provider-response-isolation.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/unit/test_response_isolation.cpp: clean pass-through, unexpected tool, tool schema violations, injection in text, arguments and structured values, malformed and empty structured JSON, every bound at the limit and one step beyond, encoding (invalid UTF-8, control characters, bidi), failed responses untouched, limits validation
- [X] T003 [P] Write tests/qt/test_response_isolation_chain.cpp: a factory chain over scripted mocks denies with the code, drops content, keeps usage and the budget ledger entry, has no model text in the message, passes clean responses byte-identically, and refuses invalid limits at build
- [X] T004 Build Release and save the failing build to .autonomy/evidence/MG-489/red-phase-build.log

## Phase 3: User Stories 1 and 2 - contract (P1)

- [X] T005 [US1] IsolationLimits (defaults and maxima from data-model.md: text 262144/4194304, tool calls 16/64, input bytes 65536/1048576, depth 32/64, string 32768/1048576, array 4096/65536, object members 512/4096), validateIsolationLimits, injectionMarker and isolateResponse in include/midigenesis/ai/response_isolation.h and src/ai/response_isolation.cpp

## Phase 4: User Story 3 - shared layer (P2)

- [X] T006 [US3] ValidatingProvider calls isolateResponse; ProviderChainOptions::isolation; build error isolation.invalid_limits; denial keeps model, usage and requestId (src/qt/provider_factory.cpp, include/midigenesis/qt/provider_factory.h)

## Phase 5: Polish

- [X] T007 Qt-free smoke in tests/core_standalone/provider_routing_check.cpp
- [X] T008 docs/guides/provider-operations.md response isolation section (markers, bounds, codes)
- [X] T009 Release build, the targeted suites plus all provider and orchestration suites, core-only build and test, arch and research checks; logs and README in .autonomy/evidence/MG-489/

## Dependencies

T001 → T002/T003 → T004 → T005 → T006 → T007 → T008 → T009.

## Parallel examples

- T002 and T003 (different test files).

## Implementation strategy

MVP: the contract (US1, US2), then the shared layer (US3).

## Phase 6: Convergence

- [X] T010 Keep an isolation response.malformed_json denial repairable in requestStructured (src/ai/structured.cpp) and add a chain-level test that a denied malformed structured reply is followed by exactly one repair turn, per Spec Edge Cases (contradicts: the full suite showed test_hybrid_run and test_provider_smoke losing their repair turn)
- [X] T011 Add S435..S444 to the source inventory of docs/round3/research/research-review.md so research.review_gate passes, per Constitution V and the MG-316 review gate (missing)
