# Tasks: No automatic resend after a failed provider call in the plan path (MG-2570)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-no-resend.md

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2570-mg-2570-extends-mg-559-crash-after-dispatch-privacy-provider-consent/RESUME.md

## Phase 2: Foundational

- [X] T002 requestPlan stops at the first failed provider call: failure "provider error (not resent): <error>", result `plan.retries_exhausted` with message "provider call failed and was not resent: <failure>"; repair loop for invalid replies unchanged, in src/ai/ai.cpp; comments in include/midigenesis/ai/ai.h

## Phase 3: User Story 1 - no resend (P1)

**Independent test**: backlog.r8_297.ac01

- [X] T003 [US1] Core check: 6 failure kinds through planWithModelFallback with a scripted counting ModelProvider (1 send each, 3-attempt limit, fallback note naming the kind and "not resent"), planted pre-change loop refused, in tests/core_standalone/mg2570_no_resend_check.cpp
- [X] T004 [US1] Register backlog.r8_297.ac01 in tests/privacy_provider.cmake; dropped-list row if the core filter drops it

## Phase 4: User Story 2 - repair stays (P2)

- [X] T005 [US2] In the same check: invalid then valid reply = 2 calls and a provider plan; invalid then provider error = 2 calls and fallback, in tests/core_standalone/mg2570_no_resend_check.cpp

## Phase 5: Polish

- [X] T006 Build, run the quickstart regex plus `^governance\.(interface_index|r6_test_honesty)$`, fill plan Results, delete RESUME.md

## Dependencies

T002 -> T003/T005 -> T004 -> T006.

## Strategy

MVP is US1; US2 guards the boundary.
