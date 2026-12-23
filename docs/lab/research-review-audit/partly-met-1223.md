# Five research items that were "partly met" (RP-413, RP-372, RP-338, RP-375, RP-332)

Group R109, 2026-12-23, times in EST. Offline, 0 USD. Scripts and raw tables: `C:/GIT/MidiGenesis-tmp/research-r/runs109/`.

## Plan of the three new measurements (written before the runs)

All exploratory; no claim about music. Programs: `check-751711186f/bin` (read only), `midigenesis_ws.exe` sha256 `89cb6c73f6114d5b`.
Unit = song or preset, n = 24, test = exact two-sided Wilcoxon, interval = 95% bootstrap over units (10,000 draws, seed 20261223). At n = 24 a paired
effect below about d = 0.60 will be missed (80% power). No margin is fixed, so an interval that includes zero is "inconclusive". A unit without a
result is reported and counted once as the worst and once as the best case.

- **A. Critic-guided against random search (RP-338).** `studio lab critic-ablation` on main-01 to main-24, compile seed as shipped, search seeds 101 to 110,
  80 proposals per arm. Outcome per song: mean over seeds of guided minus random gain. Second: 320 proposals, seeds 101 to 105. Six songs run twice; they must be
  equal. *Against guided search:* an interval that includes zero or lies below it. Known before: the score to be raised is the mean of a part of
  the critic's own six metrics, so the comparison favours the critic. I saw two calls on main-01 (seed 1; 4 and 80 proposals: one win, one loss).
- **B. The redesigned X7 (RP-338).** Pools from `generate --bars 32`, scored by `analyze`. Pilot: 8 presets, seeds 1 to 32. Among the five X7 objectives (register
  collisions reversed) the pair with the lowest mean rank correlation inside the pools is taken, if its interval is below zero; if none is, the
  lowest pair among all melody, harmony, rhythm, arrangement and interval metrics. Test: 24 other presets, seeds 1001 to 1064. Two independent objectives give
  4.74 of 64 non-dominated on average (7%). Outcome 1: front size minus its size when one objective is shuffled (200 times). Outcome 2: share of
  the front missing from the top k of an equal-weight sum (k = front size), beside a random order. *Against:* outcome 1 includes zero (no
  conflict), or outcome 2 near 0 (the sum finds the same songs).
- **C. A palette baseline (RP-375).** Program numbers of main-01 to main-24 (one author, 24 separate briefs, no album meant). Of every four songs, one is
  tested against the programs of the other three. *If more than 1 in 20 passes*, a pass of the palette check does not tell an album from loose songs of one author.
