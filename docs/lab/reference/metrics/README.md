# Metrics

Metrics are explained estimates of measurable properties of a score: pitch and interval statistics, harmony,
voice leading, tension, rhythm, groove, texture, form, development, expression, audio preview, originality and
prompt adherence. They are not judgements of taste or quality. The registry holds <!--count:metrics-->118 metrics
(compared with the built `metric_tool` by the documentation checker); 39 of them form the frozen baseline.

| Page | Contents |
|---|---|
| [metric-catalog.md](../../../../tests/resources/generated/reference/metrics/metric-catalog.md) | Every registered metric: formula, units, target range, scope, confidence, when it is unknown, overlap, source (generated; `core.metric_baseline` fails when stale) |
| [metric-registry.json](../../../metrics/metric-registry.json), [metric-schema-v1.json](../../../metrics/metric-schema-v1.json) | Machine-readable registry and its schema |
| [Round-2 metric families (mg.metrics.v1)](../../engineering/metrics-studies/studies.md#round-2-metric-families-mgmetricsv1) | The metric families in detail, with style interpretation |
| [Metric baseline audit](../../engineering/metrics-studies/studies.md#metric-baseline-audit-mg-257-schema-mgmetricsv1) | Audit of the 39 baseline metrics (MG-257) |
| [Metric calibration](#metric-calibration-mg-273-mgcalibrationv1), [Multiobjective ranking](#multiobjective-ranking-mg-274-mgrankingv1) | Calibration bands and multiobjective ranking |
| [Evaluation visualization](#evaluation-visualization-mg-276-mgevaluation_viewv1) | The studio's Evaluation dock (self-similarity, tension and energy curves) |
| [Local preference modeling](#local-preference-modeling-mg-283) | Optional local preference model |
| [Metric validity study](../../engineering/metrics-studies/studies.md#metric-validity-study-mg-287) | Metric validity study design (no human ratings collected) |

## Analyze a file

`midigenesis analyze` reports the baseline metrics with an explanation each, a composite score against a genre
weight profile and the hard gate (structural validity). Unknown metrics are left out of the composite, never counted
as zero.

```console mg-verify
$ midigenesis analyze samples/cool_jazz_sketch.mid --weights jazz
"composite": {
...
"profile": "jazz",
...
"hardGatePassed": true,
"metrics": {
...
"harmony.scale_alignment": {
```

By default `analyze` reports the 39 baseline metrics. `midigenesis analyze FILE --all` reports every metric of the
registry instead (one entry per catalogue metric, same entry shape: value, unknown, confidence, explanation; keys in
sorted order) and adds `metricCount`, the number of entries; the composite, song blocks and hard gate are the same as
without `--all`. The metrics are documented in [metric-catalog.md](../../../../tests/resources/generated/reference/metrics/metric-catalog.md) and
[Round-2 metric families (mg.metrics.v1)](../../engineering/metrics-studies/studies.md#round-2-metric-families-mgmetricsv1).

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

## Metric calibration (MG-273, `mg.calibration.v1`)

API: `include/midigenesis/analysis/calibration.h` (Qt-free). Report: `metric_tool calibrate` (JSON).
Independent oracle: `mg_oracle_stats check calibration` (`tests/oracles/stats/`, C++ since MG-863; CTest `oracle.metric_calibration`).

### What the reference material is (and is not)

The built-in reference set (`syntheticCalibrationSet()`) is **original synthetic material** written for this
project by fixed rules in `src/analysis/calibration.cpp`: three styles (`common_practice`, `pop_rock`,
`electronic`), twelve 8-bar pieces each (variants 0..11 vary tonic, progression, melody/rhythm pattern, tempo and
arrangement entry). Every piece carries the provenance label "synthetic original fixture (MG-273); ... not a
corpus; no copied music; no human ratings".

Consequences, stated plainly:

- Bands describe these synthetic pieces, i.e. the project's own explicit stylistic assumptions made measurable.
  They are **not** statistics of real-world genres and say nothing about quality or listener preference.
- No human ratings or listening data are used. Human evidence for the evaluation protocol
  (`docs/lab/engineering/protocol/human-evidence.json`) is pending and remains pending.
- The protocol's sealed held-out prompt set (`docs/lab/engineering/protocol/prompts/holdout.json`) is never read.
- Callers can calibrate on any other labelled admissible set (`calibrateMetrics(refs)`).

### Method

- **Split before fitting**: variant % 4 == 3 is held-out (3 pieces per style), the rest calibration (9 per style).
  Bands are fitted on calibration values only; changing a held-out piece cannot move a band (test
  `heldOutDoesNotMoveBands`).
- **Metrics**: all symbolic registered metrics (the registry minus the 7 audio preview descriptors: 103 of 110 when
  the summary below was measured, 111 of 118 now). Audio descriptors are render-level and listed as `not_calibrated`.
- **Distribution** per (style, metric) over known calibration values: counts, min, max, mean, q10, q25, q50, q75,
  q90 (Hyndman and Fan 1996 definition 7, register S110). Unknown values are excluded and counted, never zero.
- **Band** = [q10 - 0.02, q90 + 0.02] clamped to 0..1; fewer than 5 known values -> `insufficient` (no band;
  interpretation falls back to the MG-261 advisory range, which is unchanged).
- **Confidence** = (known / total) x min(1, known / 30) x mean metric confidence. With 9 calibration pieces it
  is at most 0.3: small synthetic samples cannot support confident targets.
- **Held-out coverage** = held-out known values inside the band / held-out known values, per target and pooled.
- **Calibrated fit** (`calibratedFit`) = 1 inside the band, else max(0, 1 - d / max(0.1, band width)): a two-sided
  distance to the band. There is no maximize-everything objective: the all-maximum vector fits worse than the
  median vector for every style (test `maximumVectorFitsWorse`).
- **Sensitivity sweeps** (`sensitivitySweep`): transpose +k semitones, tempo x (1 + 0.1k), velocity x (1 - 0.06k),
  thinning (drop notes with per-track index i % 8 < k; for k >= 8 every note is dropped and values become unknown).
  Each metric is classified invariant (< 1e-9 change), sensitive, or unknown.

### Measured summary (built-in set, `metric_tool calibrate`, Debug build, 2026-11-30)

| style | targets | sufficient | band ends below 1.0 | held-out inside / known |
|---|---|---|---|---|
| common_practice | 103 | 95 | 81 | 269 / 285 |
| electronic | 103 | 95 | 78 | 271 / 283 |
| pop_rock | 103 | 94 | 82 | 267 / 280 |

Pooled held-out coverage: 0.952 (stated expectation in the test: >= 0.5). Maximum target confidence: 0.3.
Insufficient targets (25) are mostly section/arc metrics that need three or more sections or phrase rests the
8-bar references do not have (for example `longform.energy_arc_fit`, `tension.curve_correlation`,
`form.phrase_length_entropy`). Built-in calibration plus all tests run in about 2 s in Debug.

Limitation: the held-out pieces are produced by the same rules as the calibration pieces, so high coverage shows
that bands generalise across variants of the same construction, not to other music. External validity requires an
admissible external reference set and, for preference claims, real human evidence; neither exists yet.

## Evaluation visualization (MG-276, `mg.evaluation_view.v1`)

Computation: `include/midigenesis/analysis/evaluation_view.h` (Qt-free, mg_core). Presentation: studio dock
**Evaluation** (`src/gui/evaluation.h`), tabified with Quality, Variations and Jobs.

### What is shown

| View | Definition | Notes |
|---|---|---|
| Self-similarity heatmap | MG-266 transposition-normalized bar Jaccard matrix (Foote 2000, register S028) | capped at the first 256 bars, as in MG-266 |
| Tension curve | MG-262 per-bar tonal tension proxy | unknown for bars without sounding pitched material; a proxy, not perceived tension |
| Energy curve | (onsets per quarter note) x (mean onset velocity / 127), divided by the busiest bar | 0 for bars without onsets; a proxy, not loudness or arousal |
| Per-track breakdown | default metrics `pitch.range_semitones`, `pitch.class_entropy_weighted`, `interval.mean_abs`, `rhythm.onset_entropy`, `rhythm.syncopation`, `texture.polyphony_mean`, `expressive.dynamic_range`, `harmony.dissonance_rate`, each recomputed with the unchanged registry computation on one track's notes | unknown values shown as "unknown"; audio descriptors refused (`evaluation.unsupported_family`) |
| Candidate differences | union of metric ids, B - A on the normalized scale | largest absolute difference first; rows with an unknown side last, never as 0 |

Bars run from 0 to the bar of the last note end (or the matrix size if larger). The panel recomputes only while
visible; document changes while hidden mark it stale and it recomputes when shown or on Refresh.

### Exports (Export JSON... / Export CSV..., written atomically)

- JSON: `schema`, `note`, `bars`, `self_similarity` (matrix), `tension` and `energy` (`[{bar, value|null}]`),
  `breakdown_metrics`, `tracks` (`[{track, name, role, notes, metrics:[{id, value|null, unknown, confidence}]}]`),
  `candidates` (`{a, b, note, differences:[{metric, a, b, delta}]}`).
- CSV: header `kind,row,column,value`; rows `similarity,i,j,v`, `tension,bar,,v`, `energy,bar,,v`,
  `track_metric,<track>,<metric>,v`, `difference,<metric>,a|b|delta,v`; empty value = unknown; RFC 4180 quoting.

### Tests

`tests/gui/test_evaluation.cpp` (offscreen): core view on an AABA-like fixture (repeated and transposed bars at
similarity 1), table models (counts, roles, headers), rendered plot pixels (heatmap cell colours equal the value
colour; tension and energy colours at computed curve points), exports (row counts per kind; unwritable path fails),
the studio dock and accessible names on every button and table.

Limitations: proxies describe measurable properties of the score, not listener experience; no audio view.

## Local preference modeling (MG-283)

Qt-free API: `include/midigenesis/analysis/preference.h` (namespace `mg::pref`). Tests:
`tests/unit/test_preference_model.cpp`. The MG-093 listening sessions and the MG-094 `PreferenceModel` are unchanged.

### What it does

- **Local store** of pairwise comparisons: two item ids, an outcome (first preferred, tie, second preferred), an
  optional genre and a provenance: `user` (choices made on this machine, for example imported from a local blind
  A/B session with `importListeningSession`) or `synthetic` (labelled test fixtures).
- **Genre preferences**: ratings from -2 (avoid) to +2 (prefer); 0 removes a rating.
- **Regularized Bradley-Terry ranking** (`fitBradleyTerry`): P(i preferred over j) = sigma(s_i - s_j) (Bradley &
  Terry 1952, register S039). Ties count half a win each way. The log-strengths s carry an L2 penalty
  (default 0.1), so the fit is unique and finite even when one item always wins; Newton steps on the penalized
  log-likelihood; strengths are centred (mean 0). Standard errors come from the inverse penalized information
  matrix; `low`/`high` = strength -/+ 1.96 SE are approximate ranges, not guaranteed confidence intervals.
  Fits can be restricted to one genre's comparisons.
- **Candidate ranking** (`rankCandidates`): score = strength + weight x genre rating (default weight 0.25).
  Unknown candidates get strength 0. The ranking is marked provisional unless the fit is sufficient.
- **Reset and export**: `reset()` forgets everything, `resetGenre(g)` forgets one genre's comparisons and rating;
  `exportJson()` / `importJson()` (schema `midigenesis.preferences` v1) and atomic `saveLocal(path)` /
  `loadLocal(path)`.

### Honesty and privacy

- **Sufficiency** is always reported: `none` (no comparisons), `insufficient` (fewer than 20 comparisons, a
  disconnected comparison graph, an item with fewer than 2 comparisons, or no convergence; reasons listed) or
  `sufficient`.
- **Data label**: `no data`, `local user comparisons`, `synthetic fixture only (not a human preference)` or
  `mixed user and synthetic comparisons (not a pure human preference)`. A fit without user comparisons is never
  a learned human preference.
- **No human preference data exist in this repository.** All test data are synthetic and labelled; the A/B bridge
  test records choices only to exercise the import path and nothing is persisted or reported as a result.
- **No remote upload**: the module is part of the network-free core, exports carry `"upload": "never"` and only
  the documented keys, and files are written only to the local path the caller chooses.

### Verification fixtures

- Two items, 3 wins to 1, negligible penalty: strength difference ln 3 (closed form) within 0.001.
- 8 items with known strengths, 3 000 synthetic comparisons (seed 283): fitted order equals the true order
  (Kendall tau 1.0; the test requires >= 0.9).
- Penalty 1.0 shrinks the separation-only difference below the penalty-0.01 value; both are finite.

### Errors

`pref.bad_options`, `pref.bad_comparison`, `pref.too_large` (more than 300 items per fit or 100 000 comparisons),
`pref.bad_genre`, `pref.bad_store`.

## Multiobjective ranking (MG-274, `mg.ranking.v1`)

API: `include/midigenesis/analysis/ranking.h` (Qt-free). Independent oracle: `mg_oracle_stats check ranking` (`tests/oracles/stats/`, C++ since MG-863)
(CTest `oracle.multiobjective_ranking`, via `metric_tool rank-synthetic`).

Ranking exposes trade-offs between chosen objectives instead of collapsing them into one number. A front is a set
of candidates none of which is beaten on every objective by another; it is not a quality verdict. The original
composite score, weight profiles and the MG-115 dashboard ranking are unchanged.

### Objectives and the common scale

Each objective names a registered metric, a direction and a weight (default 1). From the metric's normalized value
v (0..1): `more` -> v, `less` -> 1 - v, `target` [low, high] -> 1 inside, else max(0, 1 - d / max(0.1, high - low))
(the MG-273 calibrated fit; `objectivesFromCalibration(profile, style, ids)` builds target objectives from the
sufficient calibrated bands of a style). Higher always means closer to the stated preference.

### Dominance, unknowns and fronts

a dominates b when a >= b on every objective and a > b on at least one (Pareto dominance; Deb et al. 2002, register
S111). Unknown policy:

- `incomparable` (default): if either candidate has an unknown objective, neither dominates the other. Unknown
  values are never scored as 0; every unknown objective is listed per candidate.
- `pessimistic` (explicit): an unknown counts as -1, below every known value; two unknowns are equal.

Front 0 = candidates no one dominates; front k+1 = candidates dominated only by candidates in fronts <= k.

### Order, preference score and archive

- Crowding distance per front and objective (Deb et al. 2002): boundary members infinite, inner members add the
  gap between their neighbours on the 0..1 scale.
- Preference score = weighted mean of the policy-resolved objective values (weights > 0): under the default policy
  the known values only; under `pessimistic` an unknown counts as -1 here too (MG-647). The known-weight share reports
  how much of the weight was actually known.
- Order (`kRankingOrder`, emitted as `"order"` in the JSON): front (ascending), preference score (descending; none
  last), crowding (descending), id. Inside a front the **weighted score decides first**; crowding distance only breaks
  exact score ties, so a high-scoring inner member ranks above a boundary member with infinite crowding (test
  `orderInsideFrontScoreFirst`). Weights never lift a candidate above one that dominates it (test
  `weightsNeverOverrideDominance`, 5 weight sets x 2 policies). This is not NSGA-II crowded-comparison selection:
  crowding does not retain diversity in the order itself; the archive below does.
- Diversity archive (a separate output; it never reorders the ranking): in rank order, accept a candidate whose RMS distance (over objectives known for both) to
  every archived candidate is >= the minimum distance (default 0.05); size limit default 5; candidates with no
  known objective are skipped.

Errors: `ranking.no_objectives`, `ranking.unknown_metric`, `ranking.bad_options`.

### Unknown policy, conflict diagnostic and rankers (MG-647)

**One unknown policy.** Every ranker and the diagnostic obtain the value they use for an objective through one function,
`policyValue`. Default `incomparable` follows the **exclude** rule: an unknown value is left out of its objective and
counted, never imputed as 0 (Pareto: a pair with an unknown on either side is incomparable; scalarising rankers: the
objective is dropped from that candidate's score; diagnostic: the candidate is left out of that pair). `exclude` is
accepted as an alias name. `pessimistic` (legacy, explicit only) maps an unknown to -1 in every ranker. Reports name the
policy and print the rule text.

**Conflict diagnostic** (computed before the Pareto sort, carried by `rankingJson` as `diagnostic` and by every
selection report): per objective pair (a < b) the Kendall tau-b over candidates resolved in both, with n, `conflicting`
(tau < 0) and a not-estimable reason (`too_few` for n < 2, `constant` when either side has no variation; tau is then
null, never 0); the first-front size; the pool size; per objective the known and unknown counts and the missingness
rate (unknown / pool size); the overall missingness rate (all unknowns / (pool size x objectives)). Tau near 1 means
the objectives agree and the front collapses; negative tau means they trade off and the front is large.

**Rankers** (`selectCandidates`, report `mg.selection.v1` via `selectionJson`):

| Ranker | Order |
|--------|-------|
| `pareto` (default, unchanged until E11 reports) | the order above |
| `composite` | preference score descending, none last, id |
| `chebyshev` | max over weighted objectives of w_k (1 - v_k) with weights normalised to sum 1; ascending, none last, more resolved objectives first, id |
| `sweep` | Chebyshev for every simplex-grid weight vector (multiples of 1/steps summing to 1, default 4 steps, C(steps + m - 1, m - 1) vectors, at most 10000); most wins first, then mean rank, id |

Refusals use `ranking.bad_options` (unknown ranker or policy name, all-zero Chebyshev weights, sweep steps 0 or an
oversize grid). Under the exclude rule Chebyshev scores a candidate on its resolved objectives only, which can favour
candidates with fewer known objectives; the tie-break and the per-candidate `resolved_objectives` make this visible.
Checks: `core.r6_objective_conflict`, `core.r6_chebyshev`, `core.r6_unknown_policy` (synthetic pools with known tau,
fronts and missingness). Sources: Kendall tau-b (Kendall 1945); Chebyshev scalarisation (Miettinen 1999); simplex
lattice weights (Das and Dennis 1998); own implementation.

### Oracle fixture

`syntheticRankingCandidates()` draws 240 candidates with three objective values on a 0.1 grid (ties occur) and
about 10% unknown, from a fixed-seed integer LCG. The values are labelled with three registered metric ids only so
the objective ids validate; they are synthetic numbers, not metric computations. The oracle recomputes dominance by
brute force and fronts by definition under both policies: 0 mismatches required.

### Scale in the product

The MCP callers rank small pools: `evolve.rank` takes the project and at most 16 candidates, and `evolve.search` caps
the population at 16, generations at 8 and evaluations at 64 (`src/mcp/tools/evolution_tools.cpp`). Fronts there hold few
members, so the in-front order is mostly the preference score; crowding rarely decides.

### Not used

Bradley-Terry paired-comparison models (register S039) need human comparisons; human evidence is pending, so no
preference model is fitted. Hypervolume ranking and epsilon-dominance archives were rejected (cost, extra
parameters).

## Two-order pairwise judge (MG-631)

When two candidate versions of a song are close, a language-model judge can prefer whichever version it is shown
first. This position bias is documented for LLM judges in general (song-craft register sources S1117-S1119). It has
not been measured for music yet. MidiGenesis therefore never asks a judge only once:

- every pair is asked twice, once with version A first and once with version B first, each time with fresh arbitrary
  labels (two-character tags such as `Q7`, never `A`/`B`);
- if both answers pick the same version, that version wins; if both say tie, the result is a tie;
- any other combination is a **flip** and becomes a **tie** (default) or, with the escalate policy, an
  **escalation** that names who decides next (the owner by default). An escalation never sends anything by itself;
- a reply that is not the verdict object (`mg.lab.judge/1`, see the prompt kit K7 in
  `docs/lab/prompt-kit/07-pairwise-judge.md` (research/paper, 4dfaf356b)) is counted as **invalid**, becomes a tie (or escalation) and is never
  repaired by guessing.

The judge only sees precomputed facts about each version, never the notes, and is told it has not heard them. It
does not change the song: it creates no revision, candidate or proposal.

### Flip rate per provider

```text
midigenesis judge flip --set SET.json (--mock KIND[,KIND...] | --verdicts FILE.jsonl)
                       [--policy tie|escalate] [--escalate-to NAME] [--threshold X] [--seed N] [--text]
```

- `--set`: a fixed evaluation set (`mg.judge.set/1`, up to 500 pairs). The repository ships the synthetic set
  `tests/fixtures/judge/fixed-set.json` (8 pairs, facts written for the tests, no real songs).
- `--mock`: deterministic test judges, `consistent`, `first_position`, `second_position`, `mixed`, `malformed` or
  `all`. They run through the same durable two-order judge as a real provider, in an in-memory workspace.
- `--verdicts`: replies recorded earlier (`mg.judge.verdicts/1`, one JSON object per line with provider, `mock`,
  pair, order, labels and the reply text). Every line must state `mock`.
- Output: one JSON report (`mg.judge.flip/1`) or, with `--text`, one line per provider. A row gives pairs, valid
  pairs, flips, ties, escalations, winners, invalid and failed requests, the **flip rate** (flips divided by the pairs
  with two valid replies; `unknown` when there are none), the **first-position rate** (how often a decisive verdict
  picked the version shown first) and **usable** (flip rate known and at most 0.3, the K7 threshold).

The command never contacts a model. Rows marked `mock=true` are test judges or synthetic recordings, not model
results. Rows from real providers are marked nondeterministic.

On the shipped set the mock judges give: `consistent` flip rate 0.000; `first_position` and `second_position` 1.000
with a tie on all 8 pairs; `mixed` 0.500; `malformed` 8 invalid and flip rate unknown.

### Real judges (Claude, local Qwen)

A real judge is the studio's provider chain built for the `pairwise_judge` entry point. Each request goes through
validation, audit, privacy, the budget reservation and the consent gate. Each request is recorded in the song
workspace before it is sent (`judge.pair.request`, with the request's SHA-256). The decision is recorded before it
is shown (`judge.pair.result`). Raw replies are not stored: only their hash and the parsed verdict are kept. A
request whose result was never recorded (for example after a crash) is shown as uncertain. It is never resent
automatically: the pair is refused until the person abandons that attempt.

Measuring a real flip rate costs provider budget. That needs an owner-approved cap, and none is part of this
feature, so no real flip rate has been measured. To measure one later, run the fixed set with a capped
`pairwise_judge` chain (local Qwen for every pair; Claude only as a tie-break the person chooses), record the replies
as `mg.judge.verdicts/1` lines with `"mock": false`, and run `judge flip --verdicts`.

### Related

- Research proposal EP-10: `docs/lab/engineering-plan.md`; production strategy stage S7: `docs/lab/production-strategy.md`.
- Specification: `specs/631-mg-631-two-order-llm-judge/`.

## Musical regression library (MG-288)

A Qt-free, network-free library of original, hand-constructed musical cases that pins engine and metric behaviour
and proves that metrics respond to the defects they document, while intentional exceptions stay accepted.

- Cases, contrasts and pinned metric list: `tests/support/regression_library.h`
- Tool: `tests/tools/regression_tool.cpp` (links `mg_core` only; built in Debug, Release and the core-only preset)
- Pins: `tests/fixtures/regression/library_vN.txt` (the highest N is checked)

Metric values describe measurable properties, not musical quality. Nothing here was listened to.

### Cases (16 hand-built, 7 categories)

| Category | Cases | Planted property |
|---|---|---|
| good | `good.reference` | MG-257 `c_major_song` (reused fixture): scale melody, block chords, root bass |
| repetition | `repetition.one_bar_loop`, `repetition.varied_line` | one bar (E E G E) looped eight times vs a line that never repeats a bar |
| incoherence | `incoherence.off_key` | chromatic lead, off-chord piano clusters, bass a tritone from the root, against declared C major |
| empty | `empty.declared_silent_tracks`, `empty.all_silent` | two declared tracks that never play; three declared tracks and no notes at all |
| voice | `voice.smooth_chorale`, `voice.awkward_parallels` | four parts with common tones and steps vs parallel octaves/fifths, leaps and crossing |
| timing | `timing.quantized`, `timing.ragged` | kick/hat/bass on the grid vs fixed displacements of up to 41 ticks (about 43 ms at 120 BPM) |
| exception | ninths declared/undeclared, power riff, straight/swung declared/undeclared | intentional choices a metric would otherwise flag |

### Pinned per hand-built case

`midi_sha256` (exported MIDI), `tracks`, `notes`, `empty_tracks`, `end_tick`, `roundtrip_notes` (every sounding
track's notes and channel survive export and import), `reexport_stable` (a second export/import cycle reproduces the
first re-export byte for byte) and 29 metric values (`metric:<id>`, value with 9 decimals plus the unknown flag).
The two round-trip fields must also be 1 independently of the pins. Note: the very first export and the re-export
after import are not byte-identical (import does not reconstruct every score-only field), so the library pins note
preservation and re-export stability instead.

Engine paths (pinned): MGL compile of `tests/fixtures/mgl/compile/reference.mgl` with seed 7 (hash, tracks, notes,
source-map entries); a short synthwave song (`intro:4,verse:8,chorus:8,outro:4`, seed 288); the six evolution
mutations on `good.reference` (seed 288, substream per mutation); a section crossover of the two repetition cases;
a small evolution run (population 4, 2 generations, seed 288, pitch-72 landscape).

By reference (read, never copied or re-pinned): baseline songs `progressive_trance/2026`, `ambient/7`, `jazz/99`
against `docs/lab/engineering/benchmarks/round1-baseline.json` (hash and notes per role), and five catalog strategies against
`docs/catalog/fixtures.json`. A missing file or entry fails the check.

**Tolerance:** metric values compare with absolute tolerance 1e-9; hashes, counts and flags exactly. Debug,
Release and core-only builds produce identical values.

### Contrasts (14, not re-pinnable)

Each contrast names the metric, which case must be higher and a minimum margin on the normalized value, with the
reason taken from the construction (see the header). Margins are at most half of the effect the construction is
expected to produce. Measured margins at version 1 (from `regression_tool report`):

| Contrast | Metric | Min | Measured |
|---|---|---|---|
| repetition.block_coverage | form.repeated_block_coverage | 0.20 | 1.000 |
| repetition.novelty | development.novelty_ratio | 0.20 | 0.889 |
| repetition.pitch_repeats | pitch.repeated_ratio | 0.10 | 0.283 |
| repetition.unique_pitches | pitch.unique_count | 0.02 | 0.083 |
| incoherence.scale_fit | harmony.scale_alignment | 0.30 | 0.917 |
| incoherence.chord_fit | harmony.chord_tone_ratio | 0.30 | 0.778 |
| incoherence.dissonance | harmony.dissonance_rate | 0.05 | 0.101 |
| incoherence.chromaticism | harmony.chromaticism | 0.30 | 0.600 |
| empty.coverage | arrangement.instrumentation_coverage | 0.20 | 0.400 |
| voice.parallel_perfects | voice.parallel_perfect_rate | 0.10 | 0.267 |
| voice.crossing | voice.crossing_rate | 0.05 | 0.100 |
| voice.displacement | interval.mean_abs | 0.05 | 0.190 |
| timing.microtiming | expression.microtiming | 0.30 | 1.000 |
| timing.ensemble | groove.timing_deviation | 0.10 | 0.961 |

### Intentional exceptions (3, not re-pinnable)

- **Declared tensions** (`analysis.tensions = 2`): piano root/third/fifth/ninth over every chord. With the
  declaration `harmony.chord_tone_duration` is exactly 1 (every note is a chord tone or the declared ninth); without
  it the value is lower (0.8 at version 1).
- **Declared style**: a power-chord riff (root + fifth moving stepwise) has `voice.parallel_perfect_rate` = 1.
  `interpretMetric` reports `above` under `common_practice` and `within` under `electronic`.
- **Declared swing** (`analysis.swing = 0.666667`): the swung line (off-beat at 320 of 480 ticks) gives exactly the
  straight line's values for the swing-aware rhythm descriptors (`rhythm.onset_entropy`, `ioi_median`,
  `lhl_syncopation`, `pattern_similarity`, `metric_accent_alignment`); undeclared, `ioi_median` and
  `metric_accent_alignment` differ.

### Detecting behaviour change (selftest)

`regression_tool selftest <repo> <scratch>` checks that each of these is detected: a note moved one tick, a metric
pin off by 1e-6, a changed mutation seed, a dropped case, an extra unpinned case, a tampered pin file (copy in the
scratch directory), a malformed pin line, all contrasts with low and high swapped, and exceptions evaluated without
their declarations. The repository is never modified.

### Re-pin procedure (intended behaviour change)

1. Make the change and run `regression_tool check .`. Read every `MISMATCH` line and confirm each one is intended.
2. Run `regression_tool repin . --reason "<single-line reason naming the feature and the change>"`. This writes
   `library_v(N+1).txt` with the reason and date. It never overwrites an existing version and refuses without a
   reason (exit 2), when the target exists (exit 3), or when any contrast, exception, reference or round-trip
   property fails (exit 1).
3. Commit the new file together with the change. Older versions stay in the repository unchanged as history.

Contrasts and exceptions cannot be re-pinned away. If a metric definition changes so much that a contrast no longer
holds, the contrast must be revised in code, with its reason, in a scoped and reviewed change.

### CTest

`core.regression_library`, `core.regression_selftest`, `core.regression_repin_no_reason` (exit 2),
`core.regression_repin_empty_reason` (exit 2), `core.regression_repin_new` (writes only into the build tree),
`core.regression_repin_exists` (exit 3), `core.regression_check_missing_pins` (exit 1). Reference run: about 0.6 s
in Release and 6 s in Debug on the development machine.
