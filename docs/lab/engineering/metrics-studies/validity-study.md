# Metric validity study (MG-287)

> **No human rating exists.** Metric-versus-human correlation and inter-rater reliability are **blocked** until the
> owner-run study (MG-285) produces consented ratings. The tooling for them is implemented and verified on
> synthetic data only. Everything below is evidence that needs no listener, measured on original constructed
> material; none of it shows that a metric tracks what listeners hear.

Data: [validity-study.json](validity-study.json), reproduced exactly by CTest `metrics.validity_report`
(`validity_tool check`). Code: `include/midigenesis/analysis/metric_validity.h`.

Studied metrics: the preregistered outcomes O1 `harmony.cadence_coverage`, O2 `longform.final_resolution`, O3
`longform.energy_arc_fit`, O4 `melody.phrase_development`, O5 `interval.gap_fill`, and the critique-fitness metrics
`melody.leap_recovery`, `harmony.chord_tone_ratio`, `rhythm.accent_alignment`. Material: the 36 original MG-273
synthetic reference pieces (three styles; not a corpus, not copied music) and the MG-286 tuning-set report.

## 1. Human correlation and reliability (tooling ready, study blocked)

For owner-run data: rater mean per stimulus (preregistration v2 rule); Spearman rho (mid-ranks; Spearman 1904,
S117) and Kendall tau-b (Kendall 1938, S118) with percentile bootstrap intervals over stimuli (2000 resamples, S115)
and permutation p for rho (2000 permutations), Holm across the studied metrics per scale; Krippendorff alpha for
interval and ordinal data with missing values (S040). Undefined results (constant input, fewer than 3 stimuli) are
reported as undefined, never as 0. Command: `validity_tool human ratings.json metrics.json`.

Verification (synthetic only): hand-computed values; an independent stdlib oracle (`oracle.validity_statistics`,
110 cases, 0 mismatches); on synthetic ratings that rise with a metric the correlation is recovered with an interval
above 0 in at least 95 of 100 replications, and with independent synthetic ratings the interval contains 0 in at
least 85 of 100; alpha is 1 for identical raters, near 0 for independent raters and negative for systematic
disagreement.

## 2. Invariance (expectations stated before the run)

Tempo x 1.3 and velocity x 0.82 (MG-273 sweeps, step 3). Expectation: every studied metric unchanged
(|change| <= 1e-9), except `rhythm.accent_alignment` under velocity scaling (<= 0.05).

Result: all metrics with known values meet the expectation; `rhythm.accent_alignment` moves by up to 0.046 under
velocity scaling (within its tolerance). **`longform.energy_arc_fit` (O3) is unknown on all 36 reference pieces**, so
neither invariance nor known-groups validity can be assessed for it on this material (counted as failures).

## 3. Known groups: original versus seeded pitch shuffle

Degradation: the pitch sequence of every pitched non-drum track is shuffled (seeded); rhythm, velocities, chord map
and sections are kept. Expectations: O4, O5, leap recovery and chord-tone ratio **lower**; O1, O2, O3 and accent
alignment **unchanged** (they do not read note pitches in a way the shuffle affects). Pass rule for "lower": at least
70% of pieces lower, exact Wilcoxon p <= 0.05 and rank-biserial r < 0.

| Metric | Expected | n | Share as expected | Mean change | r [95% CI] | p | Verdict |
|---|---|---|---|---|---|---|---|
| O1 cadence coverage | unchanged | 36 | 100% | 0 | - | - | pass |
| O2 final resolution | unchanged | 36 | 100% | 0 | - | - | pass |
| O3 energy arc fit | unchanged | 0 | - | - | - | - | inconclusive (unknown) |
| O4 phrase development | lower | 36 | 69% | -0.444 | -1.00 [-1.00, -1.00] | 6.0e-8 | **fail** (11 pieces unchanged; rule needs 70%) |
| O5 gap fill | lower | 36 | 33% | +0.262 | +0.67 [+0.37, +0.88] | 2.5e-4 | **fail** (rises under shuffling) |
| leap recovery | lower | 36 | 19% | +0.029 | +0.29 [-0.11, +0.68] | 0.15 | **fail** |
| chord-tone ratio | lower | 36 | 100% | -0.456 | -1.00 [-1.00, -1.00] | 2.9e-11 | pass |
| accent alignment | unchanged | 36 | 100% | 0 | - | - | pass |

Reading: chord-tone ratio separates intact from shuffled pieces cleanly; phrase development nearly does; **gap fill
and leap recovery do not** — random pitch orders produce more filled leaps and recoveries than these constructed
pieces, so a higher value of either is not evidence of better-shaped melody on this material. Both are in the
critique fitness, and O5 is a preregistered secondary outcome.

## 4. Gaming sensitivity (single-metric random-mutation search)

Uniform random mutation (MG-281 baseline), 40 proposals per piece, six calibration-split pieces (two per style),
keep a proposal only when the target rises. Flags: gameable = mean target gain >= 0.10 while the other studied
metrics fall by >= 0.02; inflatable = gain >= 0.10 without that fall; resistant otherwise.

| Metric | Mean gain | Max gain | Mean change of others | Flag |
|---|---|---|---|---|
| O1 cadence coverage | 0 | 0 | 0 | resistant (no mutation operator changes the chord map) |
| O2 final resolution | 0 | 0 | 0 | resistant (as above) |
| O3 energy arc fit | 0 | 0 | 0 | resistant (unknown on this material) |
| O4 phrase development | +0.222 | +0.667 | +0.017 | inflatable |
| O5 gap fill | +0.150 | +0.500 | +0.028 | inflatable |
| leap recovery | +0.232 | +1.000 | -0.029 | **gameable** |
| chord-tone ratio | +0.048 | +0.125 | +0.018 | resistant |
| accent alignment | +0.159 | +0.269 | -0.038 | **gameable** |

"Resistant" for O1..O3 means the note-level operators cannot reach what these metrics read, not that they are
robust. Leap recovery and accent alignment can be raised quickly at the expense of the other metrics; both are in
the MG-286 critique fitness, which is a reason to treat critique-driven gains with caution.

## 5. Rank stability of the MG-286 arm ranking (tuning set)

Cases complete for every arm with values (78 prompt-seed cases); mean rank agreement between seeds (Kendall-style
over arm pairs) and share of 1000 prompt-bootstrap resamples that reproduce the full-data ranking.

| Outcome | Arms | Ranking (highest first) | Seed agreement | Bootstrap agreement |
|---|---|---|---|---|
| O1 | A0, A3 | A3, A0 | -0.33 | 0.51 |
| O2 | A0, A3 | A0, A3 (tied) | 0.00 | 1.00 |
| O3 | A0..A3 | A0, A3, A2, A1 | 1.00 | 0.93 |
| O4 | A0..A3 | A2, A1, A0, A3 | 0.78 | 0.55 |
| O5 | A0..A3 | A1, A2, A3, A0 | -0.11 | 0.78 |

Only the O3 ranking is stable across seeds and prompt resamples. O1 and O2 cover only A0 and A3 (A1/A2 have no
chord map), and their A0/A3 values are identical or nearly so. The O4 and O5 orderings change with the prompt
sample; MG-286 differences on them should not be read as stable rankings.

## Failures (11) and limitations

The JSON lists every failure: O3 unknown (2 invariance rows, 1 known-groups row), three known-groups failures (O4,
O5, leap recovery), two gameable metrics, and the unstable rankings for O1, O4 and O5 (bootstrap agreement below
0.8). Limitations: synthetic constructed material only; one degradation type; a weak optimiser (a stronger one could
inflate metrics marked resistant); rank stability on exploratory tuning data; no claim about listeners. Per the decision
recorded with register entry S042, no metric may serve as a quality proxy unless listener correlation is shown,
and none has been: all studied metrics remain diagnostic.

Sources: S040 (Hayes and Krippendorff 2007), S042 (Theis et al. 2015), S115 (Efron 1979), S117 (Spearman 1904), S118 (Kendall 1938), S119
(Cronbach and Meehl 1955: construct validity and known-groups reasoning).

## Updated by MG-290 (research iteration 1)

The JSON report was regenerated after the MG-286 benchmark re-run (inline-form fix). Sections 2-4 are unchanged (same
36 reference pieces). Section 5 changed: with 87-90 complete cases instead of 78, bootstrap agreement is O1 0.55, O2
1.00, O3 **0.51** (was 0.93), O4 **0.81** (was 0.55), O5 0.49 (was 0.78). The statement "only the O3 ranking is
stable" above no longer holds: O4 is now the only stable full ranking, and the O3 ordering flips between the
near-tied arms A1 and A2. The failure count stays 11 (rankings O1, O3, O5 now unstable). Backlog RB-010 proposes
pairwise stability instead of full-ranking agreement; see [round2-iteration-1.md](../research/round2-iteration-1.md).

## Updated by MG-894 (section ENERGY velocity factor)

The JSON report was regenerated (`validity_tool run . --out docs/lab/engineering/metrics-studies/validity-study.json`)
after the round-2 comparative benchmark was re-run on the MG-894 build (velocities only; see the MG-894 note in
round2-comparative-tuning.md). Sections 2-4 are unchanged. Section 5 bootstrap agreement: O1 0.55, O2 1.00, O3 **0.36**
(was 0.51), O4 **0.88** (was 0.81), O5 **0.41** (was 0.49); O3 mean seed rank agreement 0.78 (was 0.56). O4 stays the
only stable full ranking and the unstable rankings are still O1, O3 and O5; the O3 ranking now places A3 before A0 (A3, A0, A2, A1). No
statement of the MG-290 update above changes.
