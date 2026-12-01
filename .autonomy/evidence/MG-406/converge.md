# MG-406 convergence

Run 1 (after implement): checked FR-001..FR-007, SC-001..SC-005, US1..US4 acceptance scenarios, plan decisions
(Qt-free integration module, default only at startup, per-shell arrangement key, displayToken derived from
committedRevisionToken) and the constitution (Qt-free core, offline with mock adapters, test-first, honest claims).

| ID | Gap type | Severity | Source | Evidence | Remaining work |
|----|----------|----------|--------|----------|----------------|
| F1 | partial | MEDIUM | FR-005 / US4 AC3 | unknown shell names were covered by the Qt-free table only; no startup run with an unknown value | T014 |

T014 appended (Phase 8) and implemented: CTest `studio.startup_unknown_shell` (`--smoke-test --shell=unknown`)
starts the default shell and exits 0 (ctest-T014.log, 3/3 startup tests).

Notes (no gap): key overrides are one settings store for both shells, so the override saved before start covers
"classic to Studio 2.0 and back"; panel reachability uses the same request path as View > Panels (showPanel).

Run 2: no findings. Converged.

Evidence: red phase (red-phase.log, red-phase-test_shell_parity.txt: 4 failing parity checks before the
implementation, including two real gaps the gate found: a requested panel folded away by the pending MG-402 automatic
fit, and dock arrangements shared between shells); targeted Release run 438/440 with ux.usability_baseline (time
ceiling under -j 16 load) and test_studio failing under load and passing in the serial rerun (ctest-release-rerun.log,
6/6); test_shell_parity 7/7 with the parity summary (test_shell_parity-output.txt); core-only core.shell 16/16.
