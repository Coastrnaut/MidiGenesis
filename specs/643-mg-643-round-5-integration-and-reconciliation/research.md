# Research: MG-643 Round 5 integration and reconciliation

No external sources are needed; decisions follow the repository's own Round 4 pattern (MG-610).

## D1 - Where the Round 5 summary lives

- Decision: inside `scripts/final_reconcile.py`, as `round5` next to the existing `round4` summary.
- Rationale: one reconciliation report for all rounds; the Round 4 summary already defines states, sub-gates, owner
  checks and R13; readiness (`scripts/release_readiness.py`) already has a `round5` area since MG-612.
- Alternatives: a separate Round 5 report (rejected: two sources of truth).

## D2 - Separate Round 5 handoff checker

- Decision: new `scripts/round5_handoff_check.py`; `scripts/handoff_check.py` unchanged.
- Rationale: the Round 5 handoff has a different shape (a per-feature status table with an allowed status set and a
  no-fabrication rule); keeping the Round 3/4 checker untouched avoids regressions in its 20+ self-test mutations.
- Alternatives: H13+ rules in `handoff_check.py` (rejected: larger blast radius, file owned by earlier rounds).

## D3 - "Merged" evidence

- Decision: a feature counts as merged when its `specs/NNN-mg-NNN-*` directory exists on the checked tree.
- Rationale: deterministic, works in synthetic fixtures and in CI checkouts without branches.
- Alternatives: `git branch --merged` (rejected: depends on local branches, absent in CI).

## D4 - Allowed statuses

- Decision: `pass`, `merged, record pending`, `pending merge`, `owner hold`, `blocked`, `in progress`.
- Rationale: covers every situation at writing time (all Round 5 records pending; 24 features merged; 7 on branches;
  MG-621 held; MG-643 in progress) and after the lead records.

## D5 - Round 5 owner checks

- Decision: REAL-SONG-R5 (MG-642), BLIND-LISTENING-R5 (no sub-gate; `docs/guides/listening-loop.md`), PROMPT-AB-R5
  (no sub-gate; `specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md`).
- Rationale: these are the Round 5 items only the owner can close; the Round 4 checks (screenshot review, Narrator and
  others) stay in the Round 4 summary and are repeated in the handoff's owner holds.
