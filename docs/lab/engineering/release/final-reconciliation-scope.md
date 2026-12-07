# Final reconciliation: scope and procedure (MG-301, MG-580)

Status 2026-12-07: `scripts/final_reconcile.py` was retired with its tests by MG-867 (owner decision 2026-12-04;
last verdicts in [retired-checks.md](../rounds/round6/retired-checks.md)). This page and the committed
[final-reconciliation.md](final-reconciliation.md) are kept as the MG-301/MG-580 record; the commands below no longer
run.

`scripts/final_reconcile.py` writes [final-reconciliation.md](final-reconciliation.md) and `.json`. This page explains
how its scope is chosen and what the lead runs at the end of a round. The tool reads; it never edits the ledger,
contacts a network service, tags or publishes.

## Scope

- **Extended scope (MG-580).** When `.autonomy/ledger.json` has a `round3` block with integer `baseline_count` and
  `new_count` (written at Round 3 activation: 301 + 280), every ID MG-001..MG-581 is reconciled. Round 3 IDs
  (MG-302..MG-581) must be defined exactly once in `autocreator.md` (feature heading and index row) and nowhere in the
  archives, and follow the Round 2 rules (one `specs/NNN-mg-NNN-*` directory unless still pending; pass evidence with a
  source revision in the current history).
- **MG-301 scope.** Without that block the tool behaves exactly as for MG-301 (MG-001..MG-301; later records out of
  scope). The MG-301 negative suite (`governance.final_reconcile_negative`) checks this, unchanged.

## Rules

R1 plan definitions and index rows; R2 ledger presence, order and names; R3 spec directories; R4 pass evidence (checks,
native Windows check, exit 0, logs and digests, source revision); R5 real-validation evidence present with digest; R6
not-applicable reasons and blocked notes; R7 mock evidence labelled real; R8 blockers, release hold, MG-135, tags; R9
commit messages (no attribution, no forbidden wording); R10 next actions. Extended scope adds:

- R11: `docs/lab/engineering/reports/feature-evidence.md` exists and lists every ID. A stale index (its generator's `--check` fails) is a
  next action, not an error.
- R12: the MG-571 release readiness gate runs without integrity errors. Its verdict (go, pending, no-go per area) and
  the release decision (HOLD) are reported; a no-go area does not change the reconciliation result.

Also reported: per-round state counts and distinct source revisions, the owner review freshness, every pending
real-validation sub-gate as an owner action with its note (never as passed), blocked items with blockers.

## Result

`complete` only when every in-scope feature is pass or an owner hold (MG-010 withdrawn, MG-135 release candidate) and
there is no integrity error; `incomplete` while any feature is pending; `fail` on any integrity error. While Round 3
features are still waiting for their gate the expected live result is **incomplete**. A complete result is not a
listening verdict and not a release: the release stays on HOLD (owner decision OD-4).

## Lead procedure at the end of the round

1. Gate and record the last features on clean main (`python scripts/ledger.py record ...`).
2. `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
3. `build/windows-msvc/Release/mg_repo_check.exe release-readiness write` (MG-857; was `scripts/release_readiness.py write`).
4. `python -I scripts/final_reconcile.py verify --require-complete` (or `verify`, accepting "incomplete" with the
   listed reasons), then `python -I scripts/final_reconcile.py write`.
5. Commit the reports, then `python -I scripts/final_reconcile.py check` and `mg_repo_check release-readiness check`.

Until step 4 the committed report is the MG-301 one and `check` reports it as stale; `governance.final_reconcile`
(verify) keeps passing with "incomplete".
