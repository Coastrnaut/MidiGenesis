# Tasks: Bounded-domain screen of the role tools (MG-1956)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/domain-screen.md

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/1956-mg-1956-mcp-and-role-tools-system-measure/RESUME.md (removed in the last commit)

## Phase 2: Foundational

- [ ] T002 Declare ParameterDomain, CombinationSet, Collision, FailedCall, ToolScreen, ScreenReport and the three functions in include/midigenesis/mcp/domain_screen.h (fields as data-model.md; "absent" is the last value of an optional parameter)

## Phase 3: User Story 1 - domains by the section 9 table (P1)

**Independent test**: planted schemas of every kind give the table's values.

- [ ] T003 [US1] Implement buildDomain in src/mcp/tools/domain_screen.cpp: boolean/enum every value; integer width <= 128 every value; multipleOf with <= 128 steps every step; else min, max, valid default, 16 points min+(max-min)*i/17 (rounded for integers), 16 SplitMix64 points seeded by FNV-1a of "seed|tool|parameter" (1,000 redraws, shortfall noted); seed: 32 declared from seedBase plus 32 control after it; text/list/object/unbounded not covered
- [ ] T004 [US1] Domain cases in tests/core_standalone/role_tools_domain_screen_check.cpp (width 128 vs 129, step, default outside range, enum plus range, seed ranges disjoint, uncovered required refuses the tool)

## Phase 4: User Story 2 - full product or pairwise design (P1)

**Independent test**: 100,000 is a full product; 100,001+ is a pairwise design covering every value pair, size stated.

- [ ] T005 [US2] Implement buildCombinations (full product <= limit, else deterministic greedy pairwise per research R3) in src/mcp/tools/domain_screen.cpp
- [ ] T006 [US2] Combination cases (exact product sizes, 100% pair coverage, same design twice, no-parameter tool runs once) in tests/core_standalone/role_tools_domain_screen_check.cpp

## Phase 5: User Story 3 - every collision reported (P1)

**Independent test**: N flagged outputs give N collisions; the planted first-only screen is caught.

- [ ] T007 [US3] Implement screenTools (run handlers offline, call the check, list every collision and failed call, declared/control counts, verdict, statement) in src/mcp/tools/domain_screen.cpp
- [ ] T008 [US3] Report cases plus one real role tool from mcp::buildRoleClientTools on a planted workspace, the planted first-only screen ("planted first-only screen: caught") and byte-identical reruns in tests/core_standalone/role_tools_domain_screen_check.cpp
- [ ] T009 [US3] Register mcp.role_tools_domain_screen in tests/core/CMakeLists.txt and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 6: Polish

- [ ] T010 Reconfigure, build mg_core_tests through the token, run `^mcp\.role_tools_domain_screen$` and the mcp/core role tool tests
- [ ] T011 Converge; remove RESUME.md in the last commit

## Dependencies

T001 -> T002 -> T003 -> T005 -> T007; tests T004/T006/T008 follow their story; T009 -> T010 -> T011. One file per phase, so no [P].

## Strategy

MVP is US1+US2 (domains and combinations); US3 makes the screen usable with any collision check, including the future 9c matcher.
