# Tasks: Cached stable prompt prefix and opt-in batch route (MG-1330, AC-1)

**Input**: specs/1330-mg-1330-cache-prefix-batch-opt-in/ (spec, plan, data-model, contracts/batch-route.md)

## Phase 1: Setup

- [x] T001 Register `backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout` (mg_core_tests program batch_route_check, PASS_REGULAR_EXPRESSION, TIMEOUT 300) in tests/privacy_provider.cmake

## Phase 2: Foundational

- [x] T002 Add `bool cachePrefix = false;` ("default false; hashed only when true") to StructuredRequest in include/midigenesis/ai/provider.h; `requestHash` adds `cache_prefix` only when true in src/ai/consent/audit.cpp

## Phase 3: User Story 1 - stable prefix marked (P1)

- [x] T003 [US1] Mark system (as one text block) and the last tool with `cache_control: {"type":"ephemeral"}` when `cachePrefix` is set in src/qt/claude.cpp buildMessagesBody
- [x] T004 [US1] Write tests/qt/test_cache_prefix_body.cpp (option on/off bytes, empty prefix, local body unaffected)

## Phase 4: User Story 2 - batch route decision (P1)

- [x] T005 [US2] Add include/midigenesis/ai/batch_route.h and src/ai/provider/batch_route.cpp: `decideBatchRoute` with codes batch.not_opted_in, batch.consent_missing, batch.over_cap, batch.cap_unchecked and `capChecked`; register the source in the mg_core sources list
- [x] T006 [US2] Write tests/core_standalone/batch_route_check.cpp (5 route scenarios, unlimited limits, request hash on/off)

## Phase 5: Polish

- [x] T007 Build `mg_core_tests mg_qt_tests`, run the quickstart regex

## Dependencies

T002 before T003/T005. US1 and US2 independent after T002.
