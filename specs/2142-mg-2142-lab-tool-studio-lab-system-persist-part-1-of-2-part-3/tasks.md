# Tasks: Pairs of close strategies listed for review

**Input**: design documents in `specs/2142-mg-2142-lab-tool-studio-lab-system-persist-part-1-of-2-part-3/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 - See which strategies are close (P1)

**Independent test**: six planted distances, four rows in order.

- [X] T001 [US1] Add the command `review-selftest` with the planted distances to tests/tools/catalog_tool.cpp and register it as
  `backlog.cap_0514.ac03_close_pairs_listed_for_review` in tests/catalog/CMakeLists.txt (SC-001, FR-002, FR-003)
- [X] T002 [US1] Extend the existing diversity self-test in tests/tools/catalog_tool.cpp: the planted near duplicate fails and is
  listed (FR-004)
- [X] T003 [US1] Add the review distance to include/midigenesis/generators/semantic_diversity.h (FR-001)
- [X] T004 [US1] Collect the review pairs and write the section in tests/tools/catalog_tool.cpp (FR-002 to FR-005)

## Phase 2: Polish

- [X] T005 Compile the touched targets, warnings as errors
- [ ] T006 Write tests/resources/generated/catalog/semantic-diversity.md with the catalog program (left to the lead's final run; SC-003)
- [ ] T007 Run the new test and the catalog checks (run deferred to the final test run; SC-002)

## Dependencies

T003 before T004; T004 before T006.

## Implementation Strategy

One story, shipped whole.
