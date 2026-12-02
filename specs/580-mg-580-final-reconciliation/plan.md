# Implementation Plan: MG-580 Final reconciliation

**Branch**: `580-mg-580-final-reconciliation` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/580-mg-580-final-reconciliation/spec.md`

## Summary

`scripts/final_reconcile.py` gains a scope taken from the ledger: with a valid `round3` block the expected IDs are
MG-001..MG-(baseline+new) and the Round 3 plan (`autocreator.md`) joins the two archives; without it everything stays
MG-301-identical. In the extended scope the report adds per-round summaries (state counts, distinct source revisions),
the evidence index status (R11), owner review freshness, and the release readiness summary (R12), and the Markdown
title names MG-580 and the scope. New negative suite `tests/scripts/test_final_reconcile_round3.py` (synthetic
581-ID repositories) as CTest `governance.final_reconcile_round3_negative`; the existing MG-301 suite and
`governance.final_reconcile` stay unchanged.

## Technical Context

**Language/Version**: Python 3.10+ standard library; git read-only
**Primary Dependencies**: `scripts/ledger.py`, `scripts/quality_gate.py` (existing imports), `scripts/release_readiness.py` (MG-571, optional at run time)
**Storage**: reads the three plans, the ledger, `specs/`, `docs/guides/feature-evidence.md`, `docs/round2-owner-review.md`; writes only `docs/release/final-reconciliation.{json,md}` on `write`
**Testing**: CTest governance tests on synthetic temporary git repositories
**Target Platform**: Windows x64 and hosted CI (offline)
**Performance Goals**: live verify within the existing 300 s CTest timeout (a few seconds today)
**Constraints**: ledger read-only; no network; no tag/release; MG-301 rendering byte-identical without `round3`
**Scale/Scope**: 581 IDs, about 2,200 checks and logs

## Constitution Check

| Principle | Status |
|---|---|
| V Evidence-backed delivery | pass: every pass in all three rounds needs native check, logs and digests; red phase recorded |
| VI Honest claims | pass: incomplete while anything is pending; owner sub-gates listed, never passed; no quality claim |
| VII Licenses/holds | pass: release hold and MG-135 rule unchanged; readiness release decision reported |
| II Offline | pass: subprocesses only git and the repository's own generators in `--check` mode |

Post-design re-check: no violations.

## Design

- `Scope` resolution in `Reconciler.__init__` is impossible before reading the ledger, so `run()` reads the ledger
  first, sets `self.last`, `self.expected`, `self.extended`, then runs the rule passes; module constants keep their
  MG-301 values and serve as defaults.
- R1: in extended scope the plan texts are the archives plus `autocreator.md`; home file per ID: < 137 archive 1,
  < 302 archive 2, else `autocreator.md`.
- R2/R3/R4: unchanged logic over `self.expected`; R3 and R4 revision-in-history rules apply to all IDs >= 137.
- R11: `docs/guides/feature-evidence.md` must exist and mention every expected ID; freshness via
  `python -I <root>/scripts/feature_evidence.py --check` when that script exists in the root (else "not checked").
- Owner review: `python -I <root>/scripts/ledger.py owner-review --check` likewise (fresh/stale/not checked).
- R12: `release_readiness.Gate(root).run()`; Fatal -> `{"available": false, "reason": ...}`; errors -> one R12 error.
- Report fields added only in extended scope: `scope`, `rounds`, `evidence_index`, `owner_review`, `readiness`;
  `out_of_scope` becomes `none` with count 0. Markdown and printout gain the corresponding sections; legacy output
  unchanged (guarded by `self.extended`).
- Next actions add: refresh evidence index/owner review when stale; readiness unavailable.

## Project Structure

```text
scripts/final_reconcile.py                          extended scope, R11, R12, round summaries
tests/scripts/test_final_reconcile_round3.py        negative suite (581-ID synthetic repositories)
tests/CMakeLists.txt                                governance.final_reconcile_round3_negative
docs/release/final-reconciliation-scope.md          how the scope is chosen, rules, lead procedure (hand-written)
docs/round3/research/mg-580-final-reconciliation.md research note (no new source)
.autonomy/evidence/MG-580/                          red phase, suites, live verify
```

## Complexity Tracking

None.
