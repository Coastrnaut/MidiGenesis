# Tasks: research ledger evidence pointers and free-text statuses (MG-2149)

**Input**: spec.md, plan.md, research.md, contracts/ledger-evidence.md
**Tests**: requested (FR-006, FR-007: planted cases run by CTest `backlog.cap_0517.ac01_add_checker_research_ledger`).

## Phase 1: Setup

- [x] T001 Keep specs/2149-mg-2149-ledger-tool-mg-ledger-system-create/RESUME.md while the id is open

## Phase 2: User Story 1 - free-text statuses refused (P1)

- [x] T002 [US1] Planted cases `ledger/status-free-text-*` for `done (partial)`, `Done`, ` done`, `done; see notes`, `finished the work` in tools/repo_check/checks/research_ledger.cpp (each fails with `RP-NNN: unknown status "<text>"`)

## Phase 3: User Story 2 - evidence pointers (P1)

- [x] T003 [US2] Pointer reading (FR-003) and pointer problems (FR-004) in tools/repo_check/checks/research_ledger.cpp, failures `<item>: evidence pointer "<word>" is <reason>`
- [x] T004 [US2] Evidence line (FR-005) before the OK line in tools/repo_check/checks/research_ledger.cpp; update the planted `ledger/good` and `ledger/moved` expectations
- [x] T005 [US2] Planted cases: every pointer kind with exact counts, prose only, `16/16` not a path, and the four malformed pointers, in tools/repo_check/checks/research_ledger.cpp

## Phase 4: Registration and checks

- [x] T006 Create tests/repo_check/batches/mg-2149.cmake registering backlog.cap_0517.ac01_add_checker_research_ledger (`research-records --self-test`, PASS_REGULAR_EXPRESSION `research-records self-test: OK`)
- [x] T007 Re-configure, build `mg_repo_check` through the build token, run the test and the interface-index and test-honesty checks; add a core-step row if the core filter drops the test
- [x] T008 Run `mg_repo_check research-records --part ledger` by hand on the research file (SC-003); delete RESUME.md

## Dependencies

T003 before T004-T005; T002-T005 before T007; T006 before T007.

## Evidence (2026-12-21, after `git merge main` at f0470e149f)

- Log build/s6-tc-t1.log: backlog.cap_0517.ac01_add_checker_research_ledger passed; governance.interface_index,
  governance.r6_test_honesty (rerun build/s6-tc-t2.log), governance.gate_core_step_dropped_list passed.
- `mg_repo_check research-records --self-test`: OK (143 cases). By hand on the research ledger (SC-003):
  "research ledger evidence: 526 entries, 497 with a pointer (798 paths, 49 commits), 29 text only", then OK.
- Core-step row added for backlog.cap_0517.ac01_add_checker_research_ledger.
