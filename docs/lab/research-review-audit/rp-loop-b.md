# Group b: ranking, optimisation pressure and seed sensitivity

2026-12-22 (EST). Code read at origin/main 39b9708eaf. No program, build or test was run. Numbers marked "tabulated"
come from the recorded E10 and E11 files, counted after the fact; they are descriptions, not new tests. One row per
item is in `rp-loop-b.tsv`: 1 met, 4 covered, 2 duplicate, 5 needs-run, 2 needs-engineering.

## Real gaps

1. **MCP ranking hides objective conflict.** The library computes conflict, front size and missing rates for every
   ranking, but `evolve_rank` leaves them out of its answer (`src/mcp/tools/evolution_tools.cpp:719-729`).
2. **A campaign candidate can gain by losing its melody.** Below five melody notes the melody metrics are unknown
   (`src/analysis/analysis.cpp:359-362`). The guard passes unknown values
   (`src/evolution/melody_guards.cpp:280-301`) and the composite drops them and reweights (`analysis.cpp:910-923`).
   The thinning mutation removes notes (`src/evolution/evolution.cpp`, `Mutation::Arrangement`). How often this
   happens is not known; it needs a short or already thin melody.
3. **Metrics do not name a baseline.** `MetricCard` (`include/midigenesis/analysis/metric_registry.h:59-66`) has no field
   for one. Only groove and album figures come with a chance or shuffle value.

## Engineering tasks

- **T1 (RP-459).** Add the existing `diagnostic` block (pairs, front size, missing rates) to the `evolve_rank` output
  and its schema. Acceptance: two reversed objectives over ten candidates give tau -1, `conflicting` true and front size
  10, equal to `studio lab rank` on the same values. Planted failure: with the block removed, the test fails.
- **T2 (RP-459).** In `campaignGuardVerdict` (`src/evolution/campaign_guards.cpp:79-91`), flag a candidate whose melody
  metrics are unknown when the seed candidate's were known, or whose melody keeps under half the seed's notes (the
  floor the MCP guard already names). Acceptance: a planted song thinned to four melody notes is rejected with its own
  code. Planted failure: with the rule off, that song outscores the original. Example with the common weights: melody
  terms at 0 and all others at 0.7 score 0.56; without a melody the score is 0.70. Metric values do not change, so no
  new metric version is needed. The guard version must change.
- **T3 (RP-655).** Add a `baseline` field to `MetricCard`: chance, shuffle, style band, fixed target, or none with a
  reason; and an `estimator_error` field: a recorded result or "not measured". Print both wherever a card is printed.
  Acceptance: every registered metric has both. Planted failure: one metric with an empty field fails the registry check.

## Run protocols (offline, 0 USD, one named binary with its sha256)

Write the exact binary and any change to a committed protocol in a dated note before the first call.

- **P1 (RP-211).** Input: the 19 fixed pairs C01..C19; write 38 fixtures and their hand counts, and commit them first.
  Command: `studio analyze --all --mgl FILE --seeds 1 --json`, twice per fixture (76 calls). Seed 1. Pass: the two
  outputs are identical and B - A > 1e-9. Otherwise the case is falsified; unknown is reported as undefined.
- **P2 (RP-213, first part).** Input: the four album plans in `tests/fixtures/album`, seeds 7001, 7002, 7003 (12 cases
  per relation). R08: export, import, export again; the second file must be byte-identical to the first. R10: two seeds
  of one plan; written lead themes must have equal notes. R12: plan reformatted by `mgl format`; the exported file
  must be byte-identical. Pass: 0 violations of 12, and each planted control is flagged; a missed control voids the
  relation. This gives no bound for other plans. The committed protocol covers more, so a dated note must name this
  subset first.
- **P3 (RP-214, album plans only).** Input: the same four plans, seeds 7101 to 7110. Command:
  `studio analyze --all --input PLAN --seed S --json` (40 calls), plus two exports of one plan at 7101 that must be
  byte-identical. Report the seed SD of the 12 fixed metrics per plan, with median and P90. It is a description with no
  pass value; it is void if the two exports differ. Do not pool it with E09.
- **P4 (RP-567, RP-745).** Input: presets synthwave, techno, cinematic, progressive_trance, seeds 1 to 3 (12 jobs).
  Command: `midigenesis campaign FILE --dir DIR --guard on|off`. Evolved arms: population 32, 14 generations, 16
  survivors, stagnation limit 14, guard on and off. Random arm: population 256, 0 generations, guard on. Each arm has
  256 evaluations by the E10 count (32 + 14 x 16); confirm this on one job first. Then score each best song with
  `studio analyze --all --input best.mid --json`. Unoptimised measures, not in these four weight profiles:
  melody.leap_recovery, interval.gap_fill, rhythm.accent_alignment. Pass for "search helps": evolution beats random on
  the composite in at least 10 of 12 jobs (one-sided sign test p = 0.019) and is not lower on the mean of the three
  measures in at least 10 of 12. Report flagged counts; if the guard flags nothing, the guard comparison is void.
- **P5 (RP-568, RP-532).** Input: `tests/fixtures/r6/main/songs/main-04` to `main-09` and `main-20`, the seven plans whose
  recorded pools had several varying objectives. Command: `studio lab rank --plan FILE --seeds 1..200 --ranker R
  --objectives melody.leap_recovery,interval.gap_fill,harmony.chord_tone_ratio,rhythm.accent_alignment --json` for the
  four rankers (28 calls). Report pair taus, first-front size against 39.1 of 200 (four independent objectives, no
  ties), and how often first picks agree. Void if any pick is dominated, or if Pareto and composite first picks differ
  while all values are known. It describes choices only; no measure here says which pick is better.

## What the recorded runs already show (tabulated)

- **E10.** Guarded and unguarded arms are equal in all 72 cells: no evolved candidate was flagged, so the run says
  nothing about guards. Evolution and random best of 24 each lead in 34 cells, with 4 ties.
- **E11.** All four first picks have equal values in 24 of 48 pools. In 13 pools the recorded Chebyshev and sweep picks
  were dominated by another candidate. MG-1230 (pass) changed that rule; a small re-implementation of today's rule on the
  recorded values gives no dominated pick.

## Paper wording to check

- `docs/lab/paper/manuscript.md:1080` says "0 of 48 pools differed between rankers". Only the pass value never differed;
  the picked candidates differed in 24 of 48 pools. The row does say the rankers cannot differ by construction, which is
  true of the pass value alone. `technical-report.md:1512` has the same short form, with "one pass value per pool".
- `manuscript.md:392-396` (four rules for unknown values, unguarded campaigns) fits the pinned build. Main now has one
  rule for the four rankers (MG-647) and a default campaign guard (MG-671).

## Not checked

- No test was run; "met" means the test was read. Whether these tests pass today comes from the ledger only.
- The full text of every ledger entry was searched by keyword, not read, so an id with other wording could cover T1 to T3.
- E43 and E63 stay sealed and were not used. The run time of P1 to P5 was not measured.
