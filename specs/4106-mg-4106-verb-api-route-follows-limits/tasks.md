# Tasks: The Claude API verb route follows the limits (MG-4106)

**Input**: specs/4106-mg-4106-verb-api-route-follows-limits/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Tests**: requested (scripted mock; planted fault).

## Phase 1: Foundational

- [X] T001 Write tests/gui/test_verb_api_route_follows_limits.cpp: eachLimitMakesTheSessionOld, unrelatedChangeKeepsIt, networkStillCounts, priceShowsInNextPreview (386f282183)
- [X] T002 Add verbApiLimitsKey (cap, price model, input, output, cache write, cache read, currency, unpriced approval, output limit, model) and verbApiSessionCurrent to src/gui/ai_connection.h/.cpp (386f282183)

## Phase 2: User Story 1 and 2 - a lowered cap or a changed price is used by the next verb (P1)

- [X] T003 [US1] [US2] Record verbApiLimitsKey_ in buildVerbApiRoute; use verbApiSessionCurrent in verbApiRoute() and in buildVerbApiRoute's early return; retire the replaced session (src/gui/ai_connection.cpp) (386f282183)

## Phase 3: Polish

- [X] T004 Build mg_studio_tests (re-configure for the new test file) and run the quickstart regex; with scratchpad planted-fault-4106.patch and MG_PLANT_4106_EARLY_RETURN, eachLimitMakesTheSessionOld and priceShowsInNextPreview fail
- [X] T005 Fill plan Results in specs/4106-mg-4106-verb-api-route-follows-limits/plan.md

## Dependencies

MG-4105 (retire) first; T001-T003 done by reading only; T004 when builds are allowed; T005 last.

## Phase 4: Convergence

- [X] T006 Record a wording note that FR-005's "no key" means no real key: the window test plants an invented key built at run time in a memory store (allowed by the brief) per FR-005 (partial)
