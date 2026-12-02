# MG-571 Release readiness gate - evidence

Worktree agent run, 2026-12-01, on the branch based on a0a90ebc (main after the MG-563..567 merge). Tooling and docs
only: no C++ change, so no build; CMake configured once (Release preset) to register the new CTests. No network, no
provider call, no tag, no release, ledger not touched.

Built:
- `scripts/release_readiness.py` (`verify`, `write`, `check`): nine readiness areas (workspace and durability, provider
  safety and privacy, performance, accessibility, fault suites, journeys, documentation, CI, licensing and distribution),
  status precedence no-go > pending > hold > go, owner-pending real-validation sub-gates listed separately (never
  passed), blocking findings from the MG-551 manifest blockers and the newest MG-570 gate evidence verdict, owner
  decisions parsed from the packaging review, integrity rules RR1..RR4, release decision constant HOLD (OD-4).
- `tests/scripts/test_release_readiness.py` (34 cases on synthetic git repositories); CTest
  `governance.release_readiness_negative` and `governance.release_readiness` (live verify; passes only with
  "release readiness integrity: OK").
- `docs/release/release-readiness-gate.md` (rules), generated `docs/release/release-readiness.json` / `.md`, research
  note `docs/round3/research/mg-571-release-readiness-gate.md`, feature-map rationale (no new source).

Files:
- `red-phase.log`: the self-test against a stub that prints every area go: 33 run, 24 failures, 6 errors, exit 1.
- `self-test.log`: 34/34 after implementation and convergence task T018.
- `verify-live.log`: live verify (exit 0, integrity OK). Result as found: engineering verdict **no-go**, release HOLD.
  workspace go (40/40); provider pending (MG-566, MG-576 unrecorded); performance no-go (8 manifest blockers, 10/10
  passed); accessibility pending (MG-568); faults pending (MG-558..567 unrecorded); journeys pending (8 unrecorded);
  docs pending (MG-572..577); CI no-go (newest verdict refused, run 46697726807; hosted CI installs Qt 6.8.3 while the
  native gates use 6.11.1); licensing hold (MG-135, OD-3 open). 13 owner-pending sub-gates in the areas.
- `ctest-governance-docs.log`: `^(governance|docs)\.` on a configure-only tree: 67/72; the 5 failures
  (`governance.workspace_fault_oracle`, `workspace_sqlite_oracle`, `workspace_envelope_oracle`, `docs.check`,
  `docs.check_negative`) need built executables that a configure-only tree does not have ("tool not found",
  FileNotFoundError); unrelated to this feature. The two new tests and both final reconciliation tests passed.
- `analyze.md`: the /speckit-analyze report (0 critical, 0 high).

The lead regenerates the report after the last gate: `python -I scripts/release_readiness.py write`, then `check`.
