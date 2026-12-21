# Tasks: Prompt caching setting, opt-in batch route and uncached-equivalent counters

**Input**: Design documents from `/specs/1330-mg-1330-cache-prefix-batch-opt-in/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/batch-and-counter.md

**Tests**: named by the acceptance criteria, so they are part of each story.

T001 to T003 were built before this list was written (spec.md, Process record). They are ticked because the code exists.

## Phase 1: Setup

- [x] T001 Request flag `cachePrefix` (default false) in include/midigenesis/ai/provider.h, hashed only when true in src/ai/consent/audit.cpp (FR-003, FR-004)
- [x] T002 Cache marks on the system block and the last tool in src/qt/claude.cpp (FR-002)

## Phase 2: Foundational

- [x] T003 Batch decision for one request in include/midigenesis/ai/batch_route.h and src/ai/provider/batch_route.cpp (FR-007, FR-008, FR-016)
- [x] T004 Uncached-equivalent cost and counter in include/midigenesis/ai/uncached_equivalent.h and src/ai/keys/uncached_equivalent.cpp: all input classes at the input price plus output at the output price; requests without a known price counted apart (FR-017, FR-018)

## Phase 3: User Story 1 - Caching setting (P1)

**Goal**: the person can turn caching on. **Independent test**: `backlog.cap_0044.ac01_cache_setting`.

- [x] T005 [US1] `cachePrompts` and `batchOptIn` settings (stored as `providers/claude/cachePrompts` and `providers/claude/batchOptIn`; "absent or unreadable = no") in include/midigenesis/qt/providersettings.h and src/qt/providersettings.cpp (FR-001, FR-006)
- [x] T006 [US1] `cachePrefix` in ClaudeConfig (include/midigenesis/qt/claude.h) from the setting; ProviderChain sets it on every Claude request before the first layer, in its reservation and in its preview (include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp) (FR-002, FR-004)
- [x] T007 [US1] Worst-case cost of a cached request, "the dearer of the input and cache-write price", unknown without both cache prices, in src/ai/keys/budget.cpp and src/workspace/provider_budget.cpp (FR-005)
- [x] T008 [US1] Checkbox "Cache the repeated part of Claude requests" in src/gui/panels.h and src/gui/panels.cpp (FR-001); cache-write and cache-read price fields in include/midigenesis/qt/studioprefs.h, src/qt/studioprefs.cpp and src/gui/provider_studio.cpp (FR-005)
- [x] T009 [US1] The 8 scenarios of US1 in tests/qt/test_cache_prefix_body.cpp; register `backlog.cap_0044.ac01_cache_setting` in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - Batch offer and sender (P1)

**Goal**: an accepted offer is sent once, or nothing is. **Independent test**: `backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout`.

- [x] T010 [US2] Decision for n requests with the allowance check and code `batch.over_uncached_allowance` in include/midigenesis/ai/batch_route.h and src/ai/provider/batch_route.cpp (FR-007, FR-019)
- [x] T011 [US2] Offer, accept, send and collect in include/midigenesis/ai/batch_send.h and src/ai/provider/batch_send.cpp: names of "1 to 64 letters, digits, `-`, `_`; unique in the batch"; at most 100 requests; record states "saved -> submitted | refused | uncertain; submitted -> finished | cancelled"; privacy filter and reply check on each request (FR-009 to FR-015, FR-021)
- [x] T012 [US2] Mock and replay routes and scenarios 1 to 11 of US2, with the size, cancel and mixed-model edge cases, in tests/core_standalone/batch_route_check.cpp; keep the decision checks
- [x] T020 [US2] Batch part of the provider window (opt-in control, offer check, "not available" text) in src/gui/provider_studio.h and src/gui/provider_studio.cpp; scenarios 12 and 13 in tests/gui/test_uncached_counter.cpp, registered as `backlog.cap_0044.ac01_batch_offer_control` in tests/qt/CMakeLists.txt (FR-022, FR-006)

## Phase 5: User Story 3 - Uncached-equivalent counter (P2)

**Goal**: the person sees and limits the uncached-equivalent. **Independent test**: the AC-2 and AC-3 tests.

- [x] T013 [US3] Counter and allowance in the cost text of src/gui/provider_studio.cpp and src/gui/provider_studio.h, worded as in the contract (FR-017, FR-019)
- [x] T014 [US3] Scenarios 1 to 6 of US3 in tests/gui/test_uncached_counter.cpp against a loopback stand-in and a mock batch route; register `backlog.cap_0044.ac02_an_uncached_equivalent_booked_counte` (1 to 3) and `backlog.cap_0044.ac03_uncached_equivalent_allowance_is_a_d` (4 to 6) in tests/qt/CMakeLists.txt
- [x] T015 [US3] The counter's arithmetic and the cached worst case (FR-005, FR-018) in tests/core_standalone/uncached_equivalent_check.cpp; register `core.uncached_equivalent` in tests/privacy_provider.cmake

## Phase 6: User Story 4 - Study rows (P2)

**Goal**: no study row loses its cache-write tokens. **Independent test**: the AC-4 test.

- [x] T016 [P] [US4] The 3 scenarios of US4 in tests/core_standalone/study_cache_write_check.cpp (writes planted rows) and tests/evidence/token_bound/cache_write.cmake (runs it, then the reader); register `backlog.cap_0044.ac04_study_logs_cache_write_tokens_per_re` in tests/evidence/CMakeLists.txt (FR-020)

## Phase 7: Polish

- [x] T017 [P] Caching and the counter in docs/guides/privacy-security.md; dropped-list and honesty rows for the new tests in tests/governance/gate_core_step/core-step-dropped-tests.tsv and tests/r6/end_user_paths/honesty-reasons.json
- [x] T018 Build, run the quickstart tests, the existing request, audit, budget and provider window tests (SC-005) and the governance checks
- [x] T019 The fail checks of quickstart.md; results in analysis.md

## Dependencies

T004 before T010, T013 and T015. T005 before T006 and T008. T010 before T011, T011 before T012 and T015. T020 after T011 and T013. US1, US3 (window)
and US4 are independent of US2. T018 after all code, T019 last.

## Parallel example

T016 and T017 touch no file of the other tasks. US1 and US2 share no source file.

## Implementation strategy

US1 first: it is usable alone. Then US2 with US3, which share the counter, then US4.
