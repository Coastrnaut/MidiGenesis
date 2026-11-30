# Research: MG-273 Metric calibration

## Existing code inspected

- `metric_style.cpp`: `styleTargets()` is a documented, uncalibrated advisory table ("calibration against corpora
  is MG-273"); `interpretMetric` compares with it. Kept unchanged (historical gates, tests of MG-261/264/265);
  calibration adds a separate profile and `interpretCalibrated`.
- `metric_registry.cpp`: `computeMetrics` (baseline) and `detail::computeFamilyMetrics` (one round-2 family, audio
  not dispatched, added by MG-272) give every symbolic value without rendering audio.
- `tests/support/metric_reference_fixtures.h`: frozen baseline fixtures; not reused for calibration (their
  values are a regression fixture and must not become targets).
- `docs/protocol/`: preregistered protocol; its held-out prompt set is sealed and is not read by this feature.
  Human evidence (`human-evidence.json`) is pending and stays pending.

## Decisions

- **Reference material**: no admissible external corpus is available offline and copying music is excluded, so
  the reference set is original synthetic pieces built by fixed, documented rules per style. Consequence (stated
  everywhere): bands describe these synthetic pieces, i.e. the project's own explicit stylistic assumptions made
  measurable, not real-world genre statistics. Callers can pass any other labelled admissible set.
- **Split before fitting** (held-out evaluation, Theis et al. 2015 S042: evaluation must not reuse the data a
  model was fitted on): fixed by variant number, so no tuning can move pieces between parts.
- **Quantile definition**: Hyndman and Fan 1996 definition 7 (linear interpolation of order statistics), the
  default of common statistical packages; reproducible by Python `statistics.quantiles(method="inclusive")` for
  the independent oracle.
- **Band [q10, q90] +/- 0.02**: central 80% of the reference values with a small margin so equal values still
  give a usable band. Not a confidence interval; documented as a descriptive band.
- **Confidence**: known fraction x min(1, n/30) x mean metric confidence: small synthetic samples cannot give
  high confidence (9 calibration pieces -> at most 0.3).
- **Two-sided fit**: distance to the band, never "higher is better" (S020 Witek et al. 2014: groove/pleasure
  responses are inverted-U shaped, so maximizing a descriptor is not a preference model; S022 syncopation
  measures are descriptive).
- **Sweeps**: transposition, tempo, velocity, thinning as controlled perturbations documenting invariances.
- Rejected: kernel density estimates (too few samples); z-score bands (assume normality, unstable at n = 9);
  fitting bands on all pieces then reporting in-sample coverage (not a held-out check).

## Sources

- **S110 (new) Hyndman and Fan 1996**, "Sample Quantiles in Statistical Packages", The American Statistician
  50(4):361-365, DOI 10.1080/00031305.1996.10473566 (Crossref record verified 2026-11-30; article text not read).
  Claim used: statistical packages use several sample quantile definitions; definition 7 is linear interpolation
  between order statistics at (n - 1)p. Limitation: bibliographic record only; the definition is reproduced from
  its standard statement and cross-checked by the Python oracle.
- **S042 Theis et al. 2015** (existing): evaluation conclusions depend on held-out evaluation and do not transfer
  between criteria. Used for the split-before-fit rule.
- **S020 Witek et al. 2014**, **S022 Gomez et al. 2005** (existing): descriptors are not preferences; no
  maximize-everything objective.

## Reference set (worked design)

Per style, variant v = 0..11, tonic = (v x 5) mod 12, 8 bars, 4/4, PPQ 480, one chord per bar:
- `common_practice`: 90-100 BPM, progressions I-IV-V-I / I-vi-ii-V / I-ii-V-I by v mod 3, four-part block chords
  (Strings), stepwise Lead in quarter and half notes, root-position bass in half notes, no drums.
- `pop_rock`: 110-130 BPM, I-V-vi-IV / vi-IV-I-V / I-IV-vi-V, Guitar triads on beats, Lead with repeated notes and
  syncopated eighths, Bass eighths on the root, Drums kick 1/3 snare 2/4 hats eighths.
- `electronic`: 120-128 BPM, i-VI-III-VII / i-iv-VI-V / i-VII-VI-VII (minor), Pad sustained chords, Arpeggio
  sixteenths, Bass off-beat eighths, Drums four-on-the-floor with off-beat hats.
Held-out: v % 4 == 3.
