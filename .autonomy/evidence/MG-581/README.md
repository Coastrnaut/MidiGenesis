# MG-581 Handoff and next steps - evidence

Worktree agent run, 2026-12-01, on the branch after MG-580 (source revision 6709f185, main merged). Documentation and
tooling only; CMake configured to register the new CTests, nothing built. Ledger read, not edited.

Built:
- `docs/round3/handoff.md`: status (research preview, release HOLD, source revision, ledger and readiness snapshot,
  owner decisions reflected), resume command block, one-shot prompt for the next session, open work (all 41 not-pass
  IDs, holds marked), owner actions (24 pending sub-gates plus OD-3/OD-4), known limitations with evidence paths (CI Qt
  6.8.3 vs 6.11.1, refused CI verdict, performance misses, open accessibility findings, undocked panels, package
  contents, owner-only validation, real-provider runs in progress, readiness no-go), prioritised backlog.
- `.autonomy/checkpoints/2026-12-01-01.md`: state, handoff link, resume block, next action for the lead.
- `scripts/handoff_check.py` (+ `--self-test`, 19 planted defects); CTest `governance.handoff`, `governance.handoff_negative`.
- Links from README (status table) and `docs/release/packaging.md`; research note; feature-map rationale.

Files:
- `red-phase.log`: checker before the handoff existed (exit 2, missing input).
- `handoff-check.log`: OK against the live ledger (0 items passed since writing).
- `self-test.log`: 19/19.
- `ctest-governance-docs-research.log`: `^(governance|docs|research)\.` on the configure-only tree, 80/85: all new
  tests pass (handoff, handoff_negative, release_docs, release_docs_negative, release_readiness, release_readiness_negative,
  final_reconcile, final_reconcile_negative, final_reconcile_round3_negative); the 5 failures (workspace fault, SQLite
  and envelope oracles, docs.check, docs.check_negative) need built executables ("tool not found").
- `analyze.md`: /speckit-analyze report. Convergence appended and closed T012 (plan aligned with the relaxed checkpoint
  rule so the lead's later checkpoints stay valid).
