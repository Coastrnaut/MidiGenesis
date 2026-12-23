# Tasks: Documentation links exist (MG-1720)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md

## Phase 1: Setup

- [X] T001 Run `mg_repo_check docs-check --root <slot> --midigenesis <exe> --only links` on the tree once and record the result in specs/1720-mg-1720-mgl-plan-and-diagnostics-operator-persist/evidence/run.md (fix and name any broken link, FR-004)

## Phase 2: User Story 1 - A link never points at a moved file (P1)

**Independent test**: `ctest -R "^backlog\.cap_0263\.ac01_doc_links_exist$"`

- [X] T002 [US1] Write tests/cli/mgl_doc_links_mg1720.cmake: run the links section on ROOT (expect exit 0 and " 0 defects"); write a planted root under the build folder (README.md linking `moved.md` and `docs/guides/target.md#missing-heading`, target.md with another heading); expect exit 1, "moved.md (no such file)" and "(no such anchor)"; print `backlog.cap_0263.ac01: OK (...)` (FR-001..FR-003)
- [X] T003 [US1] Register `backlog.cap_0263.ac01_doc_links_exist` in tests/mgl/CMakeLists.txt with mg_repo_check and midigenesis, PASS_REGULAR_EXPRESSION "backlog.cap_0263.ac01: OK"
- [X] T004 [US1] Reconfigure, build mg_repo_check, run the test; plant a fault (expect " 1 defects" on the tree) to see it fail; record in evidence/run.md

## Phase 3: Polish

- [X] T005 Honesty and gate-scope rows if the governance checks ask for them (tests/governance/...); run `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 → T002 → T003 → T004 → T005. No parallel work (one script).

## Implementation strategy

MVP is US1 (the only story).
