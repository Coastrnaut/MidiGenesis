# Tasks: A capped request must state its output limit (MG-2353)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/max-tokens-cap.md

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2353-mg-2353-extends-mg-176-cost-and-rate-budget-privacy-provider-consent/RESUME.md

## Phase 2: Foundational

- [X] T002 Add `kMaxTokensMissingCode` ("budget.max_tokens_missing") in include/midigenesis/ai/budget.h and the preflight refusal (cost, output-token or total-token cap set and max_tokens <= 0; kind invalid request; after the price check, before the crossings; no approver, no cap hit) in src/ai/keys/budget.cpp

## Phase 3: User Story 1 (P1)

**Independent test**: backlog.r8_080.ac01

- [X] T003 [US1] Core check: 3 caps x max_tokens 0 and -1 refused with 0 sends, approver calls 0, a not-sent attempt recorded; positive limit under a cost cap admitted (1 send); no cap and no limit admitted (1 send); planted MG-176 admission refused, in tests/core_standalone/mg2353_max_tokens_cap_check.cpp
- [X] T004 [US1] Register backlog.r8_080.ac01 in tests/privacy_provider.cmake; dropped-list row if the core filter drops it

## Phase 4: Polish

- [X] T005 Build, run the quickstart regex plus `^governance\.(interface_index|r6_test_honesty)$`, fill plan Results, delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> T005.

## Strategy

Single story; MVP is the whole part.
