# Tasks: Tag filter of the candidate browser (MG-2542)

**Input**: plan.md, spec.md, data-model.md, contracts/

## Phase 1: User Story 1 - Show only the candidates I tagged (P1)

- [ ] T001 [US1] Core checks (rows carry the latest tags, tag with another filter, offered tags, cleared tag, nothing stored) in tests/core_standalone/candidate_browser_check.cpp
- [ ] T002 [US1] Offscreen slot `filterByTag` in tests/gui/test_candidate_browser_panel.cpp, registered as `backlog.r8_269.ac01` in tests/qt/CMakeLists.txt
- [ ] T003 [US1] Row tags, filter field, offered tags and the unreadable-notes note in include/midigenesis/orchestration/candidate_browser.h and src/orchestration/candidates/candidate_browser.cpp
- [ ] T004 [US1] Combo `candidateBrowserTag` in src/gui/candidate_browser_panel.h and src/gui/candidate_browser_panel.cpp

## Phase 2: Polish

- [ ] T005 Build; run the candidate browser, compare dock and accessible naming tests; add an inventory row if the UX check asks for it

## Dependencies

T003 -> T004 -> T001, T002 -> T005. One story; the MVP is the whole feature.
