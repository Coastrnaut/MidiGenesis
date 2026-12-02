# MG-580 Final reconciliation - evidence

Worktree agent run, 2026-12-01, on the branch after MG-579 (base bef0f44b, main merged). Tooling and docs only; CMake
configured to register the new CTest, nothing built. The ledger was only read; `final_reconcile.py write` was NOT run
(the lead runs it after the last gate), so `docs/release/final-reconciliation.*` are still the MG-301 report.

Built:
- `scripts/final_reconcile.py`: scope from the ledger's `round3` block (301 + 280 -> MG-001..MG-581); Round 3 IDs must be
  defined once in `autocreator.md`; R2/R3/R4/R5..R9 over all IDs; new R11 (evidence index lists every ID) and R12
  (MG-571 readiness integrity errors); report adds `scope`, `rounds` (state counts, distinct source revisions),
  `evidence_index`, `owner_review` (freshness via the repository's own generators in `--check` mode) and `readiness`;
  Markdown title "Final reconciliation (MG-580, MG-001..MG-581)". Without the `round3` block the behaviour and the
  rendering are the MG-301 ones. `scripts/release_readiness.py` gained `summary()` for this.
- `tests/scripts/test_final_reconcile_round3.py` (31 cases, synthetic 581-ID repositories); CTest
  `governance.final_reconcile_round3_negative`. The MG-301 suite is unchanged.
- `docs/release/final-reconciliation-scope.md` (scope rule, R1..R12, lead procedure); research note; feature-map rationale.

Files:
- `red-phase.log`: the new suite against the unchanged tool: 31 run, 21 failures, 6 errors.
- `round3-suite.log`: 31/31. `mg301-suite.log`: the unchanged MG-301 suite, 53/53 (a first run failed its static
  policy case because the new code contained the literal `"release"`; fixed by reading the readiness decision through
  `release_readiness.summary()`).
- `verify-live.log`: live verify, exit 0: 581 plan IDs, 581 ledger entries, states pass 540 / pending 39 / blocked 2,
  round-3 spec directories 273, distinct source revisions 19 / 16 / 13 (rounds 1/2/3), evidence index 581 IDs listed but
  stale (lead regenerates), owner review current, release readiness no-go with release HOLD, 0 integrity errors,
  result **incomplete** (every pending feature listed as a lead action; 24 owner sub-gates listed as owner actions).
- `check-committed-report.log`: `check` reports the committed MG-301 report as STALE (expected until the lead's `write`).
- `ctest-targeted.log`: `governance.(final_reconcile|release_)*` 7/7.
- `analyze.md`: /speckit-analyze report.
