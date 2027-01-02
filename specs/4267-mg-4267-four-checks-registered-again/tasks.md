# Tasks: Four checks that a clean-up unregistered run again (MG-4267)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The registrations stand on main; each task names its file and test.
Boxes are open for the independent reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - A check that exists also runs (P1)

- [ ] T001 [P] [US1] MG-1391 registered again in `tests/daw/CMakeLists.txt`. Test `governance.daw_checklist_record`.
- [ ] T002 [P] [US1] MG-2738 registered again in `tests/repo_check/batches/mg-2738.cmake`. Tests `backlog.mg_2738.ac01_negative_needs_a_reason`, `backlog.mg_2738.sc001_real_records_covered`.
- [ ] T003 [P] [US1] The planted cases of MG-3446 and MG-3447 run through `tests/repo_check/batches/mg-2149.cmake`. Test `backlog.cap_0517.ac01_add_checker_research_ledger`.
- [ ] T004 [P] [US1] The runner case of MG-3154 registered again in `tests/governance/CMakeLists.txt` and `tests/evidence/CMakeLists.txt`. Tests `backlog.mg_3154.ac01_second_run_keeps_songs`, `backlog.mg_3154.ac01_runner_keeps_first_songs`.
- [ ] T005 [US1] The two runs that stay unregistered, with reason and command, in `specs/4267-mg-4267-four-checks-registered-again/plan.md` (this feature's commit).

## Dependencies

T001 to T004 are independent; T005 completes T003.
