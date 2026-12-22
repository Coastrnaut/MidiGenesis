# Tasks: No redirect or relay on any transport path (MG-3303)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/census.md, quickstart.md

## Phase 1: Setup

- [X] T001 Confirm the census baseline: product files under src/ and include/ naming a network token (research R1) are only src/qt/llm.cpp and src/qt/netpolicy.cpp; record the counts in plan.md Results

## Phase 2: Foundational

(none: both stories are independent test files)

## Phase 3: User Story 1 - Only one place opens connections (P1)

**Independent test**: `governance.network_census` passes on the tree; both planted runs report "planted caught".

- [X] T002 [US1] Write tests/governance/network_census/network_census.cmake (starts with `cmake_minimum_required(VERSION 3.25)`): MODE=check scans src/ and include/ (*.cpp, *.h), skips comment lines, allows src/qt/llm.cpp (any token) and src/qt/netpolicy.cpp (`QHostInfo` only), checks managers = manual policy settings (n >= 1) in src/qt/llm.cpp and no other redirect policy name anywhere (contracts/census.md)
- [X] T003 [US1] Add MODE=plant_file and MODE=plant_policy to the same script: copy src/qt and include/midigenesis/qt into WORK, plant the defect, run the check and pass only when it reports the defect (FR-003)
- [X] T004 [US1] Register governance.network_census, governance.network_census_plant_file and governance.network_census_plant_policy in tests/governance/CMakeLists.txt next to governance.temp_leak_selftest, each with PASS_REGULAR_EXPRESSION and TIMEOUT 120, WORK under the build tree

## Phase 4: User Story 2 - Every transport path refuses a redirect (P1)

**Independent test**: slot `redirectRefusedOnEveryPath` of mg_qt_tests test_transport_redirect_paths.

- [X] T005 [US2] Write tests/qt/test_transport_redirect_paths.cpp slot redirectRefusedOnEveryPath: for path in {get, post, stream} and status in {301, 302, 307, 308}, first server answers with Location to a second MockHttpServer; expect transportFailure code `net.redirect`, first server +1 request, second server 0 connections, onChunk never called (FR-004)

## Phase 5: User Story 3 - A relay host is refused on every path (P2)

- [X] T006 [US3] Add slot relayRefusedOnEveryPath to tests/qt/test_transport_redirect_paths.cpp: https://team.ngrok.io and http://x.ngrok-free.app for each path, counting resolver; expect decision code `net.relay_endpoint`, 0 lookups, requestLeft false (FR-005, FR-006)
- [X] T007 [US2] Register provider.redirect_relay_all_paths in tests/qt/CMakeLists.txt beside backlog.cap_0072 (offscreen ENVIRONMENT, TIMEOUT 300)

## Phase 6: Polish

- [ ] T008 Add core-step dropped-list rows if the new tests are absent from the core build (tests/governance/gate_core_step/core-step-dropped-tests.tsv, sorted); reconfigure, build mg_qt_tests through the token and run `^(governance\.network_census.*|provider\.redirect_relay_all_paths|backlog\.cap_0072\..*|governance\.(interface_index|r6_test_honesty))$`
- [ ] T009 Write Results in plan.md (counts, test outcomes, planted faults caught, goldens unchanged)

## Dependencies

US1 (T002-T004) and US2/US3 (T005-T007) are independent; T008-T009 last.

## Parallel example

T002 and T005 touch different files and can be written together.

## Implementation strategy

MVP is US1 (the census closes the "all transports" gap); US2/US3 prove the behaviour per path.
