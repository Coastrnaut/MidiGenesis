# MG-3618 tasks

- [ ] T001 Capture the F03 fault pack and the 17-module inventory (entry point, installed by default or not) on the old layout as the reference.
- [ ] T002 [US1] Move source digest and scope checks into the core behind a `midigenesis` command; replace the Python code with calls; compare with the reference.
- [ ] T003 [US1] Move event and readback checks the same way; compare with the reference.
- [ ] T004 [US1] Move receipt and manifest checks the same way; compare with the reference.
- [ ] T005 [US2] `git mv` the 17 modules and their Python tests under scripts/experiments/mgchart/; update the `mg_offline_experiment` copy list in src/CMakeLists.txt so packaged names stay.
- [ ] T006 [US2] Add `core.chart_validation` and `cli.mgchart_modules_parity`; confirm `governance.r6_no_python_tooling` passes with no allow-list change.
- [ ] T007 [US3] Revert each extraction commit once in a scratch branch and confirm the comparison stays green; update docs/cli/README.md.
