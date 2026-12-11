# Handoff: RP-211

## To engineering (needed at T6; no change before then)

- E1: path and sha256 of the released bin-root `studio` binary to use for 0-USD offline scoring.
- E2: exact `studio analyze` flags to score one MGL file with every registry metric at a fixed seed, and confirmation
  that the JSON output is byte-identical across two runs of the same input.
- E3: for each of the 19 metrics in the record §2, whether the MG-1047 / MG-1106 independent port covers it (used
  only as a second check of the hand count; never as the source of the direction).
- E4: a released, offline way to record motif tags for an MGL fixture (needed by C15, longform.theme_recurrence); if
  none exists, C15 is reported "undefined" with that reason (no product change requested for this feature).
- E5 (after T6): each metric "falsified on this case" arrives as a finding with its case, A/B values and fixture
  hashes, for a Round 8 decision (fix, document as a blind spot, or retire).

## To the research lead

- L1: commit `docs/lab/research-review-audit/rp211-metric-falsification-residue.md` and record its sha256 here and in
  the ledger notes before T6 (acceptance: list committed before the run).
- L2: fixtures (T007) are written and hashed only together with their validation after T6.
