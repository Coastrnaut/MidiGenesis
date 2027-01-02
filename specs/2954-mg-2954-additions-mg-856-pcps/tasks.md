# Tasks: Every release tool is exercised, not only install and SBOM (MG-2954)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was done before this list. Boxes are open for the independent
reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - Each release tool can fail on its own (P1)

- [ ] T001 [P] [US1] Qt attribution and package check with planted cases, missing library included, in `tools/repo_check/checks/qt_attribution.cpp` and `tools/repo_check/checks/check_package.cpp`. Test `governance.qt_attribution`.
- [ ] T002 [P] [US1] Install, package check, SBOM with its refusals, ZIP and start in `tests/repo_check/drivers/r6-281-install-without-python.cmake`. Test `governance.r6_install_without_python`.
- [ ] T003 [P] [US1] Distribution claims with one defect per rule, in `tests/repo_check/batches/r6-281.cmake` (MG-1738). Test `backlog.cap_0271.ac02_licence_register_primary_sources`.
- [ ] T004 [P] [US1] Loader status and packaged start in `tests/repo_check/drivers/package-check-loader-status.cmake` and `tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake` (1322dba1a1 for the first). Tests `build.package_check_loader_status`, `backlog.cap_0270.ac05_packaged_start_smoke`.
- [ ] T005 [US1] The list of tools, tests and planted faults in `specs/2954-mg-2954-additions-mg-856-pcps/plan.md` (this feature's commit).

## Dependencies

T005 rests on T001 to T004.
