# Tasks: A refused evidence entry also ends with a failing exit code (MG-2085)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was on main before this list. Boxes are open for the independent
reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - A script notices that an entry was refused (P1)

- [ ] T001 [US1] Every refusal is printed and its exit code returned: `runCli` in `tools/evidence/cli.cpp`, `main` in `tools/evidence/main.cpp`. Tests: those of T002 to T004.
- [ ] T002 [US1] The real program refuses a sealed entry in a comparison run with exit code 7, and an allowed entry ends with 0, in `tests/evidence/equiv/refuses.cmake`. Test `evidence.sealed_equiv_run_refused`.
- [ ] T003 [US1] The same for a single run, in `tests/evidence/sealed_prereg/sealed_prereg.cmake`. Tests `evidence.sealed_prereg_entry_refused`, `evidence.sealed_prereg_script_refused`.
- [ ] T004 [US1] Sealed and paid entries in `run` and `run-all`, and an unreadable record, in `tests/evidence/status_guard/test_status_guard.cpp`. Tests `evidence.status_guard_sealed`, `_paid`, `_single`, `_list`, `_malformed`.
- [ ] T005 [US1] One planted fault: in `tools/evidence/cli.cpp` the refusal is printed but 0 is returned. Expected red: `evidence.status_guard_paid`, `evidence.status_guard_sealed`, the three `evidence.sealed_*` and `evidence.run_all_named_sealed_refused`; green again without it. Waits for the owner's yes to planted faults.

## Dependencies

T002 to T004 are independent of each other; all rest on T001. T005 comes last.
