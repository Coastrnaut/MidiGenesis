# Studies of the measures and the first benchmarks

Six reports, one after the other. Each describes the measures of its own day; the data files are in `tests/regression/benchmarks/`.
The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links.

## Metric baseline audit (MG-257, schema mg.metrics.v1)

The 39 round-1 metrics (`metricCatalog()` / `computeMetrics()` in `src/analysis/analysis.cpp`) are the
frozen baseline. Their IDs, order, formulas and values are unchanged by round 2. Per-metric formula, units,
direction, advisory target range, scope, confidence rule, unknown conditions, kind and overlap class are
in the generated [metric-catalog.md](../../../../tests/resources/generated/reference/metrics/metric-catalog.md) and [metric-registry.json](../../../metrics/metric-registry.json)
(schema: [metric-schema-v1.json](../../../metrics/metric-schema-v1.json)).

**Metric values are explained estimates of measurable properties, not measures of musical taste or
quality.** Dissonance, irregularity, repetition and silence may be intentional; a conformance score near 1
means "conventional", not "good".

### Frozen regression fixture

- Fixtures (`tests/support/metric_reference_fixtures.h`): `empty`, `single_note`, `drums_only`,
  `c_major_song`, `dissonant_cluster`, `syncopated_expressive`, `reference_trance` (progressive trance,
  128 BPM, D minor, seed 2026 — the preserved round-1 reference song).
- `tests/fixtures/metrics/baseline_v1.txt`: 7 x 39 lines of value, confidence and unknown flag rendered
  with `%.17g` (round-trip exact). Explanations are human text and are not frozen.
- Guards: QtTest `test_metric_registry` and the Qt-free CTest `core.metric_baseline`
  (`metric_tool check`, also run in the `windows-msvc-core` preset). Debug and Release snapshots were
  compared and are byte-identical.
- Changing a baseline metric is not allowed: an improved formula is registered under a new ID; the
  frozen file may only be regenerated together with a schema-version bump in a reviewed change
  (`metric_tool freeze` refuses to overwrite).

### Raw descriptors vs conformance (preference) scores

| Kind | Count | Metrics |
|---|---|---|
| descriptor | 22 | dissonance_rate, harmonic_rhythm_regularity, chromaticism, stepwise_ratio, motif_recurrence, contour_variety, range_usage, pitch_entropy, interval_entropy, syncopation, meter_coherence, rhythm.diversity, density_consistency, groove_consistency, register_collisions, section_contrast, polyphony, repetition_balance, velocity_range, velocity_arc, microtiming, articulation_variety |
| conformance | 17 | scale_alignment, chord_tone_ratio, cadence_strength, voice_leading_smoothness, leap_recovery, phrase_development, accent_alignment, role_separation, density_balance, instrumentation_coverage, energy_arc_fit, theme_recurrence, final_resolution, transition_smoothness, tension_resolution, form_balance, dynamic_arc_fit |

All baseline values are already normalized to 0..1; for baseline entries the raw value equals the
normalized value. New families (MG-258+) report a raw value in physical units (semitones, bits, counts)
plus a documented normalized mapping.

### Redundancy classification

`high-overlap` (expected near-complement / strong correlation; avoid weighting both):
- `rhythm.syncopation` <-> `rhythm.meter_coherence` (both functions of onset metric position).
- `harmony.scale_alignment` <-> `harmony.chromaticism` (same in/out-of-scale partition; time share vs distinct count).
- `longform.final_resolution` <-> `harmony.cadence_strength` (the final chord is the last section's end chord in most songs).

`shared-input` (same intermediate data, different statistic):
- Melody-line interval sequence: stepwise_ratio, leap_recovery, contour_variety, interval_entropy, pitch_entropy, motif_recurrence, phrase_development.
- Section density vector: section_contrast, energy_arc_fit, transition_smoothness; planned energy: energy_arc_fit, dynamic_arc_fit, velocity_arc.
- Bar onset patterns: density_consistency, groove_consistency, repetition_balance.
- Section-end chords: cadence_strength, tension_resolution, final_resolution.
- Cross-track pitch layout: register_collisions, role_separation.

`independent`: dissonance_rate, harmonic_rhythm_regularity, voice_leading_smoothness, range_usage,
rhythm.diversity, density_balance, instrumentation_coverage, polyphony, theme_recurrence, form_balance,
velocity_range, microtiming, articulation_variety.

### Gaps noted for later features

- Melody metrics use a single skyline melody line (Lead, else highest track); no per-track or polyphonic pitch statistics (MG-258).
- Interval entropy and immediate leap recovery exist; magnitude, leap share, gap-fill and repeated-figure length do not (MG-259).
- Chord-tone fit is on-beat and count based only; no duration weighting, non-chord-tone resolution, change rate, common tones, progression entropy or non-tonic cadence types (MG-260).
- `leap_recovery` returns 1.0 (confidence 0.3) when there are no leaps and `dissonance_rate` returns 0 (confidence 0.2) without simultaneities instead of unknown; frozen as-is, new metrics use explicit unknown.

Families added since the audit and their non-redundancy rationale: [Round-2 metric families (mg.metrics.v1)](#round-2-metric-families-mgmetricsv1).

Sources consulted for field vocabulary only: research register R04 (MusPy metrics), R05/R06 (jSymbolic); no code copied.

## Round-2 metric families (mg.metrics.v1)

Families appended after the 39 frozen baseline metrics. Full per-metric fields are in the generated
[metric-catalog.md](../../../../tests/resources/generated/reference/metrics/metric-catalog.md). Every new metric reports a raw value in physical units, a
normalized value in 0..1, a confidence and an explicit unknown flag; target ranges are advisory and
genre-neutral. Values are estimates of measurable properties, not judgements of taste or quality.
Independent oracle: `tests/oracles/metric_family/` (C++, standard library only since MG-843; CTest `oracle.metric_families`).

### Pitch statistics (MG-258, family `pitch`)

Scope: all pitched notes (every non-drum track). Transition metrics use one skyline line per pitched
track (top note per onset), transitions pooled across tracks, never crossing tracks.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `pitch.range_semitones` | max - min pitch | semitones | /60 | no pitched notes | `melody.range_usage` sees only the melody line; bass/pads change this one, not that one (test `distinctFromBaseline`) |
| `pitch.class_entropy_weighted` | H of duration-weighted 12-bin pitch-class histogram | bits | /log2 12 | no pitched notes | `melody.pitch_entropy` counts melody-line onsets; this weights by time over the whole texture |
| `pitch.class_transition_entropy` | H(PC_next given PC_prev) = H(prev,next) - H(prev) | bits | /log2 12 | no transitions | no baseline measures first-order pitch-class predictability |
| `pitch.unique_count` | number of distinct MIDI pitches | pitches | /48 | no pitched notes | range ignores gaps; two pieces with equal range can use 3 or 30 pitches |
| `pitch.repeated_ratio` | share of line transitions repeating the pitch | share | raw | no transitions | `melody.stepwise_ratio` excludes repeats from its denominator |
| `pitch.register_shift_jsd` | mean Jensen-Shannon divergence (log2) of octave-band (pitch div 12) duration histograms of consecutive sections with pitched notes | bits 0..1 | raw | < 2 such sections | `arrangement.section_contrast` measures density, not register |

API: `registerHistogramDistance(a, b)` returns the JS divergence of two compositions' whole-piece
octave-band histograms (nullopt when either has no pitched notes).
Invariance: all pitch metrics except the register shift are transposition invariant; the register
shift is invariant under octave transposition (tests `transpositionInvariance`).

### Interval descriptors (MG-259, family `interval`)

Monophonic policy (same as the baseline melody metrics): the melody line is the Lead track, else the
non-empty pitched track with the highest mean pitch (the first such track wins ties); polyphony is
reduced to the highest note per onset. iv[k] = pitch[k+1] - pitch[k] in semitones.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `interval.mean_abs` | mean abs(iv), repeats count as 0 | semitones | /12 | < 2 notes | no baseline measures motion magnitude; `stepwise_ratio` only classifies |
| `interval.leap_ratio` | count(abs(iv) >= 5) / count(iv) | share | raw | < 2 notes | steps, thirds and repeats are separate classes, so it is not 1 - stepwise_ratio |
| `interval.contour_reversal_rate` | sign changes of the zero-compressed contour / (moves - 1) | reversals per step | raw | < 2 moves | declared high-overlap with `melody.contour_variety`; they diverge whenever repeated notes sit between direction changes (fixture: baseline 0, new 1) |
| `interval.longest_repeat` | longest interval sequence occurring twice without overlap (first 4096 intervals) | intervals | / floor(n/2) | < 3 notes | `melody.motif_recurrence` is the share of recurring fixed 4-grams; this finds the length |
| `interval.gap_fill` | leaps (abs >= 5) whose next 1-3 intervals move contrary by at least half the leap / leaps with a continuation | share | raw | no such leap | `melody.leap_recovery` needs an immediate contrary step and returns 1.0 without leaps; fixtures show both disagreement directions |
| `interval.transition_entropy` | H(iv[k+1] given iv[k]), iv clamped to +/-12 | bits | /log2 25 | < 3 notes | `melody.interval_entropy` is zero-order over abs sizes; this is first-order and directed |

Interval entropy and immediate leap recovery are deliberately not re-implemented (baseline already has them).

### Harmonic descriptors (MG-260, family `harmony.ext`)

Read the chord map. Consecutive chord events with equal root and pitch-class set are merged before
progression descriptors. Intentional dissonance: intervals above the chord root listed in
`HarmonicSettings::tensions` (or Composition metadata `analysis.tensions`, e.g. `2,9`) count as chord
tones for the two note-based descriptors; the frozen baseline never uses this setting.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `harmony.chord_tone_duration` | chord-tone overlap time / all note-chord overlap time (all pitched tracks, all positions) | share of time | raw | no chord map or no overlap | `harmony.chord_tone_ratio` counts only on-beat onsets (fixture: baseline 1.0, new 2/7) |
| `harmony.accented_nct_resolution` | accented (on-beat) melody non-chord tones followed by a 1-2 semitone move to a chord tone / accented non-chord tones with a following note | share | raw | no such tone | no baseline looks at non-chord-tone treatment |
| `harmony.change_rate` | (merged chords - 1) / chord-map span in bars | changes per bar | /4 | no chord map | replaces "harmonic rhythm variance", which is the same statistic as `harmony.harmonic_rhythm_regularity` (CV of chord durations); rate and regularity are independent (fixture: equal regularity, rates 0 vs 0.75) |
| `harmony.common_tone_retention` | mean shared pitch classes / smaller chord size over merged changes | share | raw | < 2 merged chords | `harmony.voice_leading_smoothness` measures realized voicing motion, not chord-map content |
| `harmony.progression_entropy` | H of root-motion intervals (mod 12) between merged chords | bits | /log2 12 | < 2 merged chords | no baseline measures progression variety |
| `harmony.cadence_coverage` | 4-bar phrase ends (from the first chord) whose last two merged chords form an authentic, plagal, deceptive or half cadence / phrase ends with two chords | share | raw | no qualifying phrase end | `harmony.cadence_strength` only counts section ends on the tonic root (fixture: half cadences give 0 vs 1) |

A phrase end that falls inside a long chord uses that sounding chord as the "last" chord.

### Voice-leading descriptors (MG-261, family `voice`)

All six are neutral descriptors (kind `descriptor`): parallels, crossings, wide spacing and unresolved
tendency tones may be intentional. Sonority stream: sorted distinct pitches of every non-drum note sounding
(start <= t < end) at each distinct pitched onset t; a transition is a pair of consecutive sonorities that
differ. Sources: Tymoczko 2006 (S014) for the octave/permutation-free voice-leading size; Huron 2001 (S002)
for the part-writing observations. Independent implementation (no code from music21, jSymbolic or IDyOM).

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `voice.assignment_cost` | mean minimal pitch-class assignment cost over transitions whose sonorities both have >= 2 pitch classes (smaller set mapped to distinct pcs of the larger; leftover pcs to their nearest pc; circular distance 0..6) | semitones per transition | /12 | no such transition | `harmony.voice_leading_smoothness` pairs sorted register pitches in chordal tracks: an inversion of the same chord moves 4 semitones there and 0 here (test `assignmentCostVsBaselineSmoothness`) |
| `voice.outer_contrary_motion` | transitions (both >= 2 pitches) where lowest and highest pitch move in opposite directions / those where both move | share | raw | no transition with both outer voices moving | no metric compares bass and soprano motion |
| `voice.crossing_rate` | part pairs (tracks ordered by lower median pitch) at shared onsets where the lower part's top pitch is above the higher part's bottom pitch / observations | share | raw | < 2 parts with distinct medians sounding together | `arrangement.register_collisions` counts proximity (within 2 semitones) without order: a lead a semitone above the piano collides but does not cross (test `crossingRate`) |
| `voice.spacing_wide_rate` | sonorities with >= 3 pitches having an adjacent gap > 12 above the lowest pitch / such sonorities | share | raw | no sonority with >= 3 pitches | `arrangement.role_separation` compares track medians, not vertical spacing |
| `voice.unresolved_tendency` | unresolved / tendency tones followed by a note, per track skyline: leading tone (tonic + 11) must rise 1 semitone; seventh (root + 10) of a sounding dominant-seventh chord-map chord must fall 1-2 semitones | share | raw | no tendency tone with a following note | `harmony.accented_nct_resolution` treats accented non-chord tones in the melody; tendency tones are often chord tones |
| `voice.parallel_perfect_rate` | equal-size transitions, voices paired by register rank; voice pairs where both move: parallel when same direction and interval mod 12 is 0 or 7 in both / counted pairs | share | raw | no such voice pair | no metric looks at parallel motion |

Without a chord map only the leading-tone rule applies (the dominant-seventh rule needs the chord). In minor
keys the leading tone is the raised seventh; the subtonic (tonic + 10) is not a tendency tone. Tracks with
equal median pitch are not compared for crossing.

API: `voiceLeadingAssignmentCost(a, b)` (nullopt for an empty set) is checked against exhaustive search on
300 generated pitch-class-set pairs (test) and by the oracle on every reference-fixture transition.

#### Style-aware interpretation

`interpretMetric(value, style)` returns below / within / above / unknown against the style's advisory range
(normalized value), falling back to the registry range when the style has no entry; `styleFrom(c)` reads
Composition metadata `analysis.style`. Styles never change raw or normalized values. Ranges are documented
conventions, uncalibrated until MG-273, and are not quality judgements.

| metric | common_practice | pop_rock | electronic | registry (neutral) |
|---|---|---|---|---|
| `voice.assignment_cost` | 0.00-0.40 | 0.00-0.50 | 0.00-0.60 | 0.05-0.40 |
| `voice.outer_contrary_motion` | 0.30-0.70 | 0.10-0.60 | 0.00-0.60 | 0.20-0.70 |
| `voice.crossing_rate` | 0.00-0.05 | 0.00-0.30 | 0.00-0.50 | 0.00-0.15 |
| `voice.spacing_wide_rate` | 0.00-0.10 | 0.00-0.50 | 0.00-0.70 | 0.00-0.30 |
| `voice.unresolved_tendency` | 0.00-0.20 | 0.00-0.70 | 0.00-1.00 | 0.00-0.50 |
| `voice.parallel_perfect_rate` | 0.00-0.02 | 0.00-0.60 | 0.00-1.00 | 0.00-0.30 |

### Tonal tension descriptors (MG-262, family `tension`)

A **tonal tension proxy**, not perceived tension or emotion, and no quality judgement. Windows are bars
of the meter map that contain sounding pitched notes; each pitch class is weighted by the time pitched
notes overlap the bar and placed on the unit circle of fifths (angle 2*pi*((7*pc) mod 12)/12); c is the
weighted centroid, k the centroid of the tonic triad of the key in effect at the bar (minor third for
minor, aeolian, harmonic_minor, melodic_minor, dorian, phrygian, locrian; major third otherwise, including
unknown scale names). Proxy T = (|c - k| / 2 + (1 - |c|)) / 2. A bar belongs to a section when
startBar <= bar < startBar + bars. API: `tonalTensionCurve(c)` returns the per-bar windows.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `tension.pc_dispersion` | mean (1 - abs(c)) over windows | 0..1 | raw | no sounding bar | `pitch.class_entropy_weighted` ignores tonal geometry: C+G and C+F# both have 1 bit, dispersion 0.034 vs 1.0 (test `dispersionVsEntropy`) |
| `tension.centroid_motion` | mean abs(c(w+1) - c(w)) over consecutive sounding bars | circle-of-fifths distance (0..2) | /2 | < 2 sounding bars | `harmony.change_rate` counts chord-map changes; this measures how far the sounding tonal centre moves |
| `tension.key_distance` | mean abs(c - k) | circle-of-fifths distance (0..2) | /2 | no sounding bar | `harmony.scale_alignment` is binary scale membership; a V or IV chord is fully in scale but 1/3 away from the tonic triad |
| `tension.curve_correlation` | Pearson(section planned tension, mean section T) | -1..1 | (r+1)/2 | < 3 sections with sounding bars or zero variance | `longform.tension_resolution` checks chord-label tension at section ends; `longform.energy_arc_fit` correlates planned energy with note density |
| `tension.resolution_lag` | per non-flat section, bars from the first peak of T to the first later bar with T <= midpoint(peak, section min); censored at the section end (counted unresolved) | bars | /8 | no non-flat section with >= 2 sounding bars | `longform.tension_resolution` is a binary per-section verdict without timing |

Known values (C major, whole-bar triads): I distance 0, IV and V 1/3, F# major 1.2879; triad dispersion
0.3560; proxy I 0.178, IV = V = vi 0.261, V7 0.299, F# 0.5, chromatic cluster C-C#-D-D# 0.558. I-V7-I rises
and falls in all 12 keys (test `cadenceRiseAndFallAllKeys`). Known limitation: a bare fifth (C+G, proxy
0.147) scores below the full tonic triad; values are not comparable with published tension-ribbon numbers.

Provenance and legal review: concepts from Lerdahl 2001 (S008) and Lerdahl & Krumhansl 2007 (S007) (distance
from the tonic plus surface dispersion) and Herremans & Chew 2016 (S010) (cloud diameter, cloud momentum,
tensile strain) were re-derived on a circle of fifths; no spiral-array parameters, tables, data or code were
reused, and no GPL tool (IDyOM, jSymbolic) was consulted. Opposing evidence: tension also depends on
dynamics, tempo, register and rhythm (Farbood 2012, S009), so this proxy is never presented as overall
tension. This family only measures existing notes and has no generation path.

### Rhythmic descriptors (MG-263, family `rhythm.ext`)

All notes with positive duration take part (drums included). Grid: sixteenth notes; onsets are quantized
with floor(x + 0.5) after optional deswing. Metrical hierarchy per bar (level 0 = bar start, larger =
weaker; `metricLevel(num, den, slot)`): numerator 4 splits 2x2, 2 -> 2, 3 -> 3, other numerators into equal
pulses; 6/8, 9/8, 12/8 split into dotted beats then 3 eighths; beats then halve down to sixteenths. Swing:
`RhythmSettings::swing` (or Composition metadata `analysis.swing`, valid 0 < s < 1, default 0.5 =
straight) maps the swing point inside each quarter note onto the straight off-beat before quantization.
Sources: Longuet-Higgins & Lee 1984 (S019, via secondary summaries), Fitch & Rosenfeld 2007 (S023), Gomez
et al. 2005 (S022); syncopation is a descriptor with a mid-range advisory band, never to be maximized
(Witek et al. 2014, S020). Independent implementation.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `rhythm.onset_entropy` | H of (meter, slot) over distinct grid onsets | bits | / log2(slots of the longest onset bar) | no notes | `rhythm.meter_coherence` is the on-beat share; quarters and syncopated quarters can share it while entropy differs |
| `rhythm.ioi_median` | median inter-onset interval of distinct grid onsets / 4 (histogram: `interOnsetHistogram`) | quarter notes | /4 | < 2 onsets | `rhythm.diversity` measures spread: steady eighths and steady quarters both give 0 there, 0.5 vs 1.0 here (test `interOnsetHistogramAndMedian`) |
| `rhythm.duration_entropy` | H of durations in sixteenths (1..64) | bits | /6 | no notes | `expression.articulation_variety` is the gate-ratio CV of pitched notes |
| `rhythm.lhl_syncopation` | per track, pairs of consecutive onsets: max(0, strength of strongest slot strictly between - strength of the first), mean per pair | levels per pair | /4 | no track with 2 onsets | `rhythm.syncopation` averages fixed per-note weights (off-beat eighths 0.5 whatever follows); here 11/7, and the same onsets give 0 in 3/4 but 1/3 in 6/8 |
| `rhythm.pattern_similarity` | mean 1 - Hamming/slots over all pairs of equal-length bars (first 256 bars with onsets) | share | raw | < 2 comparable bars | `rhythm.groove_consistency` is consecutive-bar Jaccard: A A B A gives 2/3 there, 0.875 here |
| `rhythm.metric_accent_alignment` | Pearson(summed velocity per onset, -level) | -1..1 | (r+1)/2 | < 3 onsets or zero variance | `rhythm.accent_alignment` compares on-beat vs off-beat mean velocity: stacked kick+hat on 1 and 3 is neutral (0.5) there, r = 0.9045 here |

Worked fixtures (tests `lhlSyncopationAcrossMeters`, `swingDeclaredAndUndeclared`): straight eighths 0;
off-beat eighths over two 4/4 bars 11/7; 3/4 off-beat eighths 1.2; eighths swung 2:1 equal the straight
values on all six descriptors when swing 2/3 is declared, and read literally otherwise (inter-onset
histogram {1, 3} sixteenths). Tempo changes never change any value.

### Cross-track groove descriptors (MG-264, family `groove`)

Relations between parts (tracks with notes of positive duration; a drum-kit track is one part). Kick =
GM pitches 35/36 on drum tracks (role drums/percussion or MIDI channel 10; other kits are out of scope).
Tolerance for near-coincident onsets: ppq / 8 ticks (a thirty-second note, inclusive). Grid-based
descriptors use the MG-263 sixteenth grid and declared swing. Following the register decision for Janata
et al. 2012 (S025) the family describes shared-pulse coherence between tracks, not density; it predicts
neither groove nor pleasure (Witek et al. 2014, S020; Madison 2006, S024). API:
`computeGrooveDescriptors(c, RhythmSettings)`.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `groove.kick_bass_alignment` | (kicks with a bass onset within tol + bass onsets with a kick within tol) / (kicks + bass onsets), distinct ticks | share | raw | no kick or no bass onset | no metric relates two specific parts |
| `groove.complementary_coverage` | (union slots - busiest part's slots) / (slots of bars 0..last onset bar - busiest part's slots) | share | raw | < 2 parts or busiest part fills every slot | `rhythm.onset_entropy` / `rhythm.groove_consistency` see the merged texture, not who fills which gap |
| `groove.accent_agreement` | mean Pearson over part pairs of per-(meter, slot) mean loudest velocity (>= 3 shared positions, variance both sides) | -1..1 | (r+1)/2 | no qualifying pair | `rhythm.metric_accent_alignment` correlates the merged texture with the meter; parts can each follow the meter yet disagree with each other |
| `groove.onset_collision_density` | slots struck by >= 2 parts / occupied slots | share | raw | < 2 parts | `arrangement.register_collisions` is pitch proximity of overlapping notes, not rhythmic coincidence |
| `groove.timing_deviation` | mean abs time difference (ms, tempo map) between each onset of part i and the nearest onset of part j > i within tol (earlier on ties) | milliseconds | /30 | no near-coincident pair | `expression.microtiming` is the share of off-grid onsets of one stream; this measures offsets between parts and is 0 for two identically humanized parts |

Synthetic multitrack fixtures (test `test_metric_groove`): kick-bass 6/8 = 0.75; drums {0,4,8,12} + bass
{0,6,10} + lead {2,3,14}: coverage 5/12, collisions 1/9; accent agreement 1.0 for proportional profiles and
(1 - 2 x 0.9622504)/3 with an inverse third part; bass 10 ticks late: 10.4167 ms at 120 BPM, 20.8333 ms at
60 BPM (alignment is tempo invariant, timing deviation intentionally in physical time).

#### Genre-conditioned targets

Advisory ranges on the normalized value, added to the style table (`interpretMetric(value, genre)`,
metadata `analysis.style`). Uncalibrated conventions until MG-273; not quality judgements.

| metric | house | funk | rock | hiphop | registry (neutral) |
|---|---|---|---|---|---|
| `groove.kick_bass_alignment` | 0.50-1.00 | 0.30-0.80 | 0.50-0.95 | 0.40-0.90 | 0.40-0.90 |
| `groove.complementary_coverage` | 0.30-0.80 | 0.40-0.90 | 0.20-0.70 | 0.20-0.70 | 0.20-0.80 |
| `groove.accent_agreement` | 0.60-1.00 | 0.40-0.80 | 0.60-1.00 | 0.50-0.90 | 0.55-0.95 |
| `groove.onset_collision_density` | 0.30-0.80 | 0.10-0.50 | 0.30-0.80 | 0.20-0.60 | 0.15-0.60 |
| `groove.timing_deviation` (ms / 30) | 0.00-0.20 | 0.05-0.50 | 0.00-0.40 | 0.10-0.70 | 0.00-0.50 |

Known limitation (MG-263 grid, shared by MG-264): under a declared swing a straight (unswung) off-beat
eighth maps to exactly 1.5 sixteenths, a rounding boundary; with a rounded swing declaration (e.g.
0.6667 instead of 2/3) it can fall to either neighbouring slot. Declare swing only for material that is
actually swung.

### Texture descriptors (MG-265, family `texture`)

Neutral descriptors (kind `descriptor`): thick or thin, silent or continuous, layered or constant are
stylistic choices, never better or worse. Pitched notes (role not drums/percussion, duration > 0, pitch
0..127) sound on [start, start + duration). The pitched sweep splits time at every note boundary; d =
distinct sounding pitches (unisons doubled across tracks count once), o = distinct octave bands (pitch div
12); statistics are weighted exactly by time over the spans where d > 0 (silence excluded). Beats follow
the meter map (beat = denominator note) from tick 0 to the end of the last note of any track, at most the
first 65,536. Sources: MusPy metric documentation (S030; polyphony, empty-beat rate concepts, MIT, no code
used), jSymbolic 2.2 (S031; coverage checklist only, GPL, not consulted for code); polyphony is a count of
sounding pitches, not a perceived voice count (Huron 1989, S061). API: `computeTextureDescriptors(c)`,
`textureDensityCurve(c)`.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `texture.polyphony_mean` | time-weighted mean of d over sounding time | pitches | (raw-1)/7 | no pitched note | `arrangement.polyphony` samples beats only and averages silence in: off-beat staccato gives 0 there, 1 here (test `distinctFromBaseline`) |
| `texture.polyphony_variance` | time-weighted population variance of d | pitches^2 | /4 | no pitched note | no metric measures how the thickness changes |
| `texture.empty_beat_rate` | beats overlapped by no note (drums included) / beats | share | raw | no note | no metric measures silence; `rhythm.density_consistency` counts onsets per bar |
| `texture.sustained_overlap` | distinct pitched onset ticks t with a pitched note start < t < end / onset ticks | share | raw | < 2 onset ticks | block chords are thick (polyphony 3) with overlap 0; a pad under a melody gives 0.6 (test `blockChordsVsPad`) |
| `texture.register_occupancy` | time-weighted mean of o over sounding time | octave bands | (raw-1)/4 | no pitched note | `pitch.range_semitones` is the whole-piece extent: a three-octave monophonic sweep is 36 there, 1 here |
| `texture.active_track_variance` | population variance over beats of tracks with a note overlapping the beat | tracks^2 | /4 | no note or < 2 beats | `arrangement.density_balance` compares note counts: 16 + 16 notes with the bass throughout or entering at bar 2 are equal there, 0 vs 0.25 here |
| `texture.density_arc` | Pearson(onsets per quarter note of each bar 0..last onset bar, sin(pi (i + 0.5) / B)) | -1..1 | (r+1)/2 | < 3 bars or constant density | `arrangement.section_contrast` is order-free: bars 1 2 4 2 1 and 4 2 1 1 2 (one section each) are equal there, +0.8859 vs -0.7635 here |

Worked fixtures (test `test_metric_texture`): empty -> all unknown; monophonic quarter notes C4..C5 ->
polyphony 1, variance 0, register 1, sustained 0, empty beats 0, active variance 0, arc unknown (2 bars);
pad C3-E3-G3 held under lead quarters in bar 0, bar 1 silent, one lead note in bar 2 -> polyphony 3.4,
variance 1.44, register 1.8, sustained 3/5, empty beats 4/9, active variance 8/9, density curve 1.75 / 0 /
0.25, arc -0.6099942813304187. Known limitation: octave bands split at B/C, so a close voicing B3-D4 counts
two bands.

#### Style interpretation (texture)

Advisory ranges on the normalized value (uncalibrated conventions until MG-273; values never depend on style).

| metric | common_practice | pop_rock | electronic | registry (neutral) |
|---|---|---|---|---|
| `texture.polyphony_mean` | 0.29-0.57 (3-5 pitches) | 0.14-0.57 | 0.00-0.71 | 0.00-0.60 |
| `texture.empty_beat_rate` | 0.00-0.15 | 0.00-0.10 | 0.00-0.30 | 0.00-0.25 |
| `texture.sustained_overlap` | 0.20-0.80 | 0.20-0.90 | 0.00-1.00 | 0.10-0.90 |
| `texture.active_track_variance` | 0.00-0.25 | 0.00-0.30 | 0.05-0.60 | 0.00-0.50 |

The family measures existing notes with textbook statistics and has no generation path.

### Form and recurrence metrics (MG-266, family `form`)

Neutral descriptors (kind `descriptor`): more repetition, contrast or novelty is not better. Analysed bars
0..B-1, B = min(256, bar of the last pitched onset + 1) - the quadratic work is capped at 256 x 256 bar
comparisons and explanations say when the cap applied (`kFormMaxBars`). Bar material = set of (sixteenth
slot of the onset in the bar, pitch minus the lowest pitch starting in the bar) over pitched notes (drums
excluded); S(i, j) = Jaccard similarity, 0 when either bar is empty, so a transposed bar is identical.
Novelty: unweighted checkerboard kernel, 2 bars per side, along the diagonal (concept from Foote 2000, S028,
and Muller's FMP, S029; re-derived for symbolic bars, no FMP text or code used). APIs:
`formSelfSimilarityMatrix(c)`, `formNoveltyCurve(c)`, `phraseLengths(c)`, `computeFormDescriptors(c)`.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `form.self_similarity_mean` | mean S over pairs of non-empty bars | similarity | raw | < 2 non-empty bars | `longform.repetition_balance` counts exact one-bar strings per track; transposed repeats score 0 there |
| `form.repeated_block_coverage` | bars inside a repeated block (diagonal run of identical bars, min(run, lag) >= 2; both occurrences) / non-empty bars | share | raw | < 2 non-empty bars | X Y X' Y' transposed a fifth: repetition_balance 0, coverage 1 (test `distinctFromBaseline`) |
| `form.section_contrast` | mean over consecutive sections of 1 - mean S over their bar pairs | dissimilarity | raw | < 2 sections with material | `arrangement.section_contrast` is the density CV: equal-density sections of unrelated material give 0 there, 1 here |
| `form.motif_recurrence` | non-empty bars with S >= 0.75 to another bar / non-empty bars | share | raw | < 2 non-empty bars | `melody.motif_recurrence` counts exact melody interval 4-grams; this is bar-level, all pitched parts, tolerant of small changes |
| `form.boundary_novelty` | mean N(s) at declared section starts 2 <= s <= B-2; N = within-side mean - cross mean | -1..1 | (r+1)/2 | no such boundary | no metric checks whether declared boundaries coincide with material changes |
| `form.phrase_length_entropy` | H(bits) of melody phrase lengths (quarter notes, floor(x+0.5)); a phrase ends at a rest of >= one beat | bits | /3 | < 2 phrases | `melody.phrase_development` compares fixed two-bar segments |

AABA vs shuffled (test `aabaVsShuffled`, `sectionsAndNovelty`): A bars share 3 of 5 material elements with
each other (0.6), B likewise, A vs B 0. AABA: mean 0.4, coverage 0.75, recurrence 0.75, section contrast
(0.3 + 1 + 1)/3, novelty 0 / 0.6 / 0.6 at bars 4 / 8 / 12 (mean 0.4). The same 16 bars shuffled (no
repeated adjacent pair) keep mean 0.4 and recurrence 0.75 (both order-free by design) but coverage drops to
0 and boundary novelty to 1/6. Transposing the second A changes nothing. Phrases 4,4,8,2 quarter notes:
1.5 bits. A 2,000-bar piece is analysed over its first 256 bars well under one second (test `quadraticCap`).
Limitations: material is relative to the lowest onset pitch, so a changed bass register changes the bar;
novelty depends on the 2-bar kernel; values are uncalibrated (MG-273).

This family is a symbolic, measurement-only adaptation of audio novelty from windowed feature similarity.

### Development metrics (MG-267, family `development`)

How the melody line (baseline policy) treats its opening motif. iv = intervals (semitones), ioi = inter-onset
intervals (ticks); cell j = iv[4j..4j+3] with its ioi (full cells only); cell 0 = the motif M. Later cells
are classified, first match: same intervals with one constant ioi ratio to M (1 repeat, > 1 augmentation,
< 1 diminution, otherwise variation); -M inversion; -reverse(M) retrograde; reverse(M) retrograde
inversion; Levenshtein distance <= 1 variation; else other. Transposition never matters. Textbook motivic
vocabulary (Caplin 1998, S017; development motivated by Herremans & Chew 2019, S011); independent
implementation, no generator code called. APIs: `developmentCellClasses(c)`, `motifReturnTicks(c)`,
`computeDevelopmentDescriptors(c)`.

| id | kind | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|---|
| `development.motif_edit_distance` | descriptor | mean Levenshtein(cell, M) over later cells | edits per cell | /4 | no later cell | `melody.phrase_development` compares fixed two-bar segments positionally, not against the motif |
| `development.transformation_diversity` | descriptor | distinct classes other than other | classes | /7 | no later cell | motif followed by its inversion: baseline `melody.motif_recurrence` 0 (no recurring 4-gram), diversity 1 (test `distinctFromBaseline`) |
| `development.thematic_return_timing` | descriptor | mean gap between exact (transposed) occurrences of M, sliding, opening included | quarter notes | /64 | < 2 occurrences | `longform.theme_recurrence` counts sections with motif-tagged notes, without timing or detection |
| `development.novelty_ratio` | descriptor | later 4-interval windows never heard at an earlier position / (n - 4) | share | raw | < 5 intervals | `melody.motif_recurrence` is order-free; here the first hearing of a figure counts as new |
| `development.repetition_balance` | conformance | 4 r (1 - r), r = related later cells / later cells | 0..1 | raw | no later cell | `longform.repetition_balance` counts exact one-bar patterns per track |

Known transforms and controls (test `test_metric_development`): motif +2 +2 -4 +7 followed by repeat,
inversion, retrograde, retrograde inversion, augmentation (quarters), diminution (sixteenths), variation
(+2 +2 -4 +5) and an unrelated cell: classes recognised in order, edit distance 17/8 = 2.125, diversity 7,
returns at 0, 960, 4800, 6720 ticks (mean gap 14/3 quarter notes), novelty 23/32, balance 0.4375. The same
onsets with the pitches permuted (shuffled control): 3.875, 0, unknown (no return), 1, 0. A motif repeated
four times: novelty 0.25 (only its rotations are new), balance 0.

Repetition balance is the family's only conformance metric: it encodes the common "unity and variety"
convention (an even mix scores 1), uncalibrated until MG-273 and not a quality judgement. Limitations: one
motif (the opening cell); cells are aligned to multiples of four intervals, so a transform starting off that
grid is classified "other" (exact returns are still found by sliding search); rhythm-only development is
not modelled. The family only measures existing notes.

### Expressive descriptors (MG-268, family `expressive`)

Neutral descriptors of how the notes are performed: dynamics, articulation, tempo map, phrase endings and
accent patterns. MIDI velocity is an instrument-dependent control value, not perceived loudness. Vocabulary
from the KTH performance rule system (Friberg, Bresin & Sundberg 2006, S026: phrasing, articulation, final
lengthening, accents) and Todd 1992 (S027, phrase-level dynamics); concepts only, no Director Musices code;
these descriptors measure and never render. API: `computeExpressiveDescriptors(c)`.

**Missing data.** Step-sequenced or quantized MIDI often writes one velocity for every note. When every
velocity a velocity-based descriptor considers is identical, it reports unknown with "constant velocity: no
dynamics recorded" instead of 0 or a perfect score (reference fixture `dissonant_cluster`); articulation,
tempo deviation and phrase-end lengthening do not read velocity and stay known. A single tempo in the tempo
map is treated as a steady declared tempo (deviation 0, known); a file that never set a tempo cannot be told
apart from one declared at the default tempo (documented limitation).

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `expressive.velocity_contour_correlation` | Pearson(pitch, velocity) on the melody line | -1..1 | (r+1)/2 | < 3 notes, constant pitch or velocity | `expression.velocity_arc` correlates velocity with a fixed 4-bar sine regardless of the melody |
| `expressive.dynamic_range` | max - min of per-bar mean velocity of pitched notes | velocity steps | /127 | < 2 bars, constant velocity | `expression.velocity_range` is note-level spread: alternating 40/120 notes give 80/127 there and 0 here (test `dynamicRange`) |
| `expressive.articulation_ratio` | mean min(1, duration / time to the next distinct onset in the track) | gate ratio | raw | no note with a later onset | `expression.articulation_variety` is the CV of gate ratios: uniform staccato is 0 there and 0.5 here |
| `expressive.tempo_deviation` | tick-weighted mean abs(BPM - mean BPM) / mean over [0, end of last note) | relative | /0.2 | no note | `expression.microtiming` counts off-grid onsets, not tempo-map changes |
| `expressive.phrase_end_lengthening` | mean over melody phrases (MG-266 rule, >= 3 notes) of last duration / mean of the others | ratio | /4 | no such phrase | no metric looks at phrase-final notes |
| `expressive.accent_consistency` | 1 - within-position / total sum of squares of velocity, positions (meter, sixteenth slot) with >= 2 notes, all tracks | share | raw | no repeated position, constant velocity | `rhythm.metric_accent_alignment` asks whether accents follow the meter: consistent off-beat accents are negative there and 1 here |

Known dynamics fixtures (test `test_metric_expressive`): velocity = pitch on 60 64 67 72 67 64 60 -> +1,
132 - pitch -> -1; bars at 60 / 80 / 100 -> range 40; accents 60 120 60 120 repeated -> 1, swapped every
other bar -> 0, three patterned bars plus one flat bar -> 0.75; staccato half-length notes 0.5, legato 1;
tempo 120 then 96 BPM over equal halves -> 12/108 = 1/9; phrase-final notes twice as long -> 2.0.
Shared helper: the MG-266 phrase rule is now `detail::melodyPhrases` (used by `phraseLengths` with unchanged
output).

### Audio preview descriptors (MG-269, family `audio`)

Signal measurements of a **render**, not of the composition. Every value describes the 16-bit PCM preview
produced offline by the project's own original oscillator renderer (`mg::audio::render`, instrument set
`midigenesis-osc-v1`: no samples, SoundFonts, third-party code, downloads or audio models) at fixed settings:
22050 Hz stereo, 1 s release tail, default gain and soft limiter, mute/solo respected, at most 600 s
(`audioPreviewOptions()`). The float render is quantized exactly like the WAV export (`encodeWav16`), so the
values can be recomputed bit-exactly from the exported file. Samples are read as int16 / 32768; the mono
fold-down is the mean of the channels. API: `previewPcm(c)`, `pcmFromBuffer(b)`, `decodePcm16Wav(bytes)`,
`computeAudioDescriptors(clip)`, `computeAudioPreviewDescriptors(c)`; `metric_tool audio-describe <wav>` and
`audio-render <fixture> <wav>` serve the oracle.

| id | formula (raw) | units | normalized | unknown when | why it is not redundant |
|---|---|---|---|---|---|
| `audio.rms_dbfs` | 20 log10 sqrt(mean mono^2) | dBFS | (raw+60)/60 | invalid/empty clip, silent clip | no symbolic metric sees mix level; velocity is a control value, gain and limiter act after it |
| `audio.peak_dbfs` | 20 log10 max abs(sample), all channels; -120 for digital zero | dBFS | (raw+60)/60 | invalid/empty clip | sample peak (not true peak) |
| `audio.clipping_ratio` | samples with abs(int16) >= 32767 / samples | ratio | min(1, 100 raw) | invalid/empty clip | peak at full scale says one sample clipped; the ratio says how many |
| `audio.crest_factor_db` | 20 log10(max abs mono / RMS mono) | dB | raw/20 | invalid/empty clip, silent clip | RMS and peak move together with gain; crest does not |
| `audio.silence_fraction` | 10 ms windows (floor(rate/100) frames) with RMS < -60 dBFS / windows | ratio | raw | invalid/empty clip | `texture.empty_beat_rate` counts beats with no sounding note; release tails, quiet instruments and the 1 s tail make these differ |
| `audio.transient_density` | windows with RMS >= -40 dBFS and >= 2x the previous window, >= 5 windows apart, per second | 1/s | min(1, raw/10) | invalid/empty clip, silent clip | symbolic onset counts ignore attack time: a slow pad attack adds a note but no transient |
| `audio.spectral_centroid_hz` | mean over non-silent 1024-frame blocks of sum f_k abs(X_k) / sum abs(X_k), periodic Hann, k = 0..512 | Hz | raw/(rate/2) | invalid/empty clip, silent clip, no full non-silent block | timbre: depends on the instrument program, invisible to every note-based metric |

**Timbre vs composition.** Same notes on program 0 (triangle) and program 80 (sawtooth lead): every one of
the 103 non-audio registry values is identical while the spectral centroid of the sawtooth preview is more
than 1.5 times higher (test `timbreNotComposition`). Same instrument, 4 vs 8 short notes in the same span:
transient density and the symbolic inter-onset metrics both move (test `compositionChangesTransients`).
Therefore audio values must never be read as compositional evidence; the symbolic families are the
composition description. Every preview explanation names the instrument set and says it describes the
preview audio, not the composition.

**What a rendered-audio descriptor cannot say:** perceived loudness (no K-weighting or gating; ITU-R
BS.1770 LUFS is not computed), true peak (no oversampling), perceived brightness, quality, mix intent, or how
the music sounds on real instruments or another synthesizer. The naive oscillators alias, and the centroid
includes that energy because it describes the actual render. Content above 11025 Hz is not represented at
the preview rate. The limiter keeps previews below full scale, so clipping is expected to be 0 for previews
and is exercised by analytic PCM. Muted and non-soloed tracks are silent but still count towards the
render length (end of the last note plus the tail), as in the existing renderer (test `muteAndSolo`). The fixed-threshold energy-rise detector (Bello et al. 2005: the simplest
detector family) misses onsets masked by overlapping legato notes, release tails and dense mixes: the
reference previews give 1.09 transients/s for `c_major_song` (2 lead notes/s, legato) and 0.29/s for
`reference_trance`, so transient density is a property of the render's energy envelope, not a note count.
Reference previews (Debug = Release): `c_major_song` RMS -26.7 dBFS, peak -8.4, crest 18.2 dB, centroid
1060 Hz; `drums_only` centroid 2080 Hz, silence 0.49; `reference_trance` RMS -16.7 dBFS, peak -2.2, centroid
2436 Hz; `empty` silence 1 with four unknowns.

**Analytic PCM fixtures** (test `test_metric_audio`, oracle closed forms, 22050 Hz): 1 kHz sine, amplitude
0.5, 1 s: RMS -9.031 dBFS, peak -6.021 dBFS, crest 3.010 dB, silence 0, clipping 0, centroid within 2% of
1000 Hz, one transient per second; half sine / half silence: silence 0.5 (+/- one window), RMS 3.010 dB
lower; full-scale square: clipping 1, crest 0 dB; unit clicks every 0.25 s in 2 s: 4 transients per second
(two clicks 20 ms apart count once). Unknowns: empty composition (only the silent tail) -> silence 1, peak
-120 dBFS, clipping 0 known, RMS / crest / transients / centroid unknown ("silent clip"); preview beyond
600 s -> all seven unknown with `audio.too_long`; 3 channels, 1000 Hz rate, ragged or empty PCM -> all
unknown; a clip shorter than 1024 frames -> centroid unknown. Sources: Peeters et al. 2011 (Timbre
Toolbox), Bello et al. 2005 (onset detection), Harris 1978 (windows), ITU-R BS.1770-5 (what is not
measured); concepts only.

### Originality and diversity measurements (MG-270, `midigenesis/analysis/diversity.h`)

Batch and pairwise **similarity measurements**, not single-piece metrics: the registry is unchanged (110).
Every comparison and batch report carries the fixed disclaimer `kSimilarityDisclaimer`: a similarity
measurement against the given batch and the project's own references only, **not a legal determination of
originality, infringement or non-infringement**. No verdict field exists. References are passed in memory
with provenance `original`, `project:fixture:<name>` or `project:output:<id>`; anything else is refused
(`originality.unapproved_reference`). Nothing is fetched, cached or written; no outside music is compared.
The MG-085 `fingerprint` / `screenOriginality` are unchanged.

**Fingerprint.** Per pitched track: notes with duration > 0, highest note per onset, onset order. Step into
note i (i >= 2) = (interval p_i - p_(i-1) clamped -12..12, rhythm class round(2 log2(IOI_i / IOI_(i-1)))
clamped -6..6). A unit is 4 consecutive steps (6 notes); the fingerprint is the set of units over all pitched
tracks, each with every occurrence (track, start of the first note, end of the last note, note ids).
Intervals give transposition invariance; inter-onset ratios give invariance to the tempo map and to uniform
scaling of note values (augmentation). Not invariant to rubato, non-uniform rhythm changes, inversion,
ornamentation or re-harmonization; short common figures (scales, arpeggios) can match between independently
written pieces. Units are explicit token tuples (no hashing). After Doraisamy & Rueger 2003 (interval and
IOI-ratio n-grams).

| measure | definition | unknown when |
|---|---|---|
| similarity | Jaccard of unit sets; distance = 1 - similarity | either fingerprint empty (fewer than 6 notes on every line, drums only) |
| containment | shared units / units of one piece (both directions) | as above |
| duplicate rate | items whose similarity to some earlier item is >= 0.8, / items with a fingerprint | fewer than 2 items with a fingerprint |
| nearest-neighbour distance | per item, minimum distance to another batch item; mean and minimum over items | item without fingerprint or no other item |
| coverage | references whose nearest-other-reference radius (k = 1) contains a batch item strictly, or at distance 0, / references with a fingerprint (after Naeem et al. 2020) | fewer than 2 references with a fingerprint, or no batch item with one |

The ball is strict because disjoint material saturates at distance 1 and must not count as covering.

**Original synthetic overlap fixtures** (`test_diversity`; melodies written for the test with interval
vocabularies |iv| 1..4, 5..7, 8..10 and 11..12 so overlaps can be counted by hand): a 24-note melody M vs M
transposed +5, M with every tick doubled, M at 90 BPM or with a tempo change: similarity 1 with 19 located
matches; M vs a piece made of M's first 12 notes and new material: 7 shared of 19 + 19 units, similarity 7/31,
all matches inside the first 12 notes; M vs unrelated material: 0; a dotted rhythm on M's pitches: < 0.5.
Batch {M, U, M+5, V, M-3}: duplicate rate 2/5, nearest distances 0, 1, 0, 1, 0 (mean 0.4). References
{U, V, M} with batch {M+5, Z}: coverage 1/3 (only M covered). Oracle: `metric_tool diversity` (7 reference
fixtures plus `c_major_song` transposed +3 and with all ticks doubled) is recomputed independently: the
variants duplicate `c_major_song` (distance 0), duplicate rate 2/6. Sources: Doraisamy & Rueger 2003, Naeem
et al. 2020, Yang & Lerch 2020 (intra/inter-set distances).

### Structure adherence (MG-271, `midigenesis/analysis/structure_adherence.h`)

Typed evaluation of a structured request against a composition; extends, and does not change, the MG-084
`promptAdherence`. Requests come from a song plan (`structureRequestFromPlan`), a compose request
(`structureRequestFromCompose`) or are built directly; no prompt text is parsed and no evaluation prompt set is
read. Not a registry metric (registry unchanged, 110). Every item has a constraint id, a hard/soft category,
requested and actual text, a satisfied flag and an exact region (section index and label, start bar, end bar
exclusive, tick range, track, offending note ids). Score = satisfied weight / total weight, hard 2, soft 1.

| constraint | category | rule | region |
|---|---|---|---|
| `section.exists` | hard | the i-th requested section has an i-th composition section (sections matched by order) | requested cumulative bar position |
| `section.label` | soft | labels equal (reported, never used to re-match) | section |
| `section.bars` | hard | bars equal | section |
| `section.energy` | soft | relative energy = section density (notes per bar, all tracks) / largest section density, within 0.25 | section |
| `section.required_role` | hard | a note of the role starts in the section | section |
| `section.excluded_role` | hard | no note of the role starts in the section; one item per offending track | track, offending notes |
| `section.motif_return` | soft | a note tagged with the motif id starts in the section (untagged reuse: MG-266/267 metrics) | section |
| `section.key` | hard | declared key at the section start (last key change at or before it, else the global key): same tonic and scale family | section |
| `section.key_estimate` | soft | Krumhansl-Schmuckler estimate of the section's own notes matches; estimated from notes only (no chord-map emphasis, never the song's last chord; actual reads "estimated from notes") | section |
| `song.duration` | hard | within one bar (MG-084 rule) | whole song |
| `song.required_role` / `song.excluded_role` | hard | role plays / is silent anywhere | whole song or offending track |
| `song.excluded_pitch_class` | hard | no pitched (non-drum) note with the pitch class; one item per offending track | track, offending notes |

Composition sections beyond the requested ones are not evaluated. Invalid requests (energy outside 0..1,
bars < 1, pitch class outside 0..11, tolerance < 0, duration <= 0) are refused with `adherence.bad_request`.
Planted-violation fixture (`test_structure_adherence`): a two-section piece checked against a three-section
request reports exactly nine unsatisfied items, each at its planted region: energy of section a (soft, bars
0-4), section b two bars short (hard, bars 4-6), Bass missing in b (hard), Pad playing in b (hard, Pad track,
bar 5, the three pad notes), motif m1 not returning (soft), declared key C instead of G (hard) and its
estimate (soft), missing section c (hard, bars 8-10) and the planted C# (hard, Lead track, bar 2, that note);
hard 6, soft 3. A key change at bar 4 turns the declared-key item satisfied. A piece composed from a compose
request has 0 hard violations against its own structure request. Oracle: `metric_tool adherence` on
`c_major_song`, `reference_trance` and `drums_only` (fixed request: bars = actual, energy 0.5, Bass required,
Pad excluded per section; Lead required and pitch class 1 excluded for the song) recomputed independently.
Sources: Krumhansl & Kessler 1982, Temperley 1999 (key estimate and its limits).

### Metric localization (MG-272, `midigenesis/analysis/localization.h`)

`localizeMetric(c, id, options)` recomputes one registered symbolic metric on **slices** of the piece and
points at the regions that make a song-level value what it is. A slice is a copy of the composition that keeps
only the slice's notes (sections, chords, keys, tempo and meter maps and the other, emptied, tracks are kept),
so metric definitions are unchanged: bar slices (bars 0 to the bar of the last onset, notes starting in the
bar), track slices (one per track with notes) and phrase slices (MG-266 melody phrases, notes of all tracks
starting within the phrase). Values come from the round-1 computation for baseline metrics and from
`detail::computeFamilyMetrics` (the same family functions and settings `computeExtendedMetrics` uses) for
round-2 metrics; the song-level value is therefore the registry value (checked for every symbolic id on six
reference fixtures). Audio descriptors are refused (`localization.unsupported_family`): they describe the whole
render. Unknown ids and invalid options are refused (`localization.unknown_metric`, `localization.bad_options`).

Per kind, the typical value is the median of the known slice values (at least two; robust to the outlier
being searched for, Hampel 1974); deviation = value - typical. Slices with |deviation| >= 0.15 (normalized
scale, configurable) are flagged, ranked by |deviation| then kind then index, with confidence = slice
confidence x min(1, |deviation| / 0.3) and an advisory suggestion naming the slice, bars, track, value,
typical value, the metric's direction text and the supporting note ids, ending "Advisory only; nothing was
changed." Supporting note ids are every note of the slice (track order, then onset order). Unknown slices are
listed with their reason and never flagged. Limitation: metrics that depend on context across slice borders
(transitions, phrase relations, energy-arc fits) see less context in a slice; their slice values can be unknown
or narrower in meaning; slices are diagnostics, not a decomposition of the song value.

Planted-defect fixture (`test_localization`): 8 bars of consonant I-IV-V-I with a separate track holding the
cluster C# D F# G# in bar 5 only. `harmony.dissonance_rate` bar slices: typical 0, bar 5 the only flagged bar,
its note ids include all four cluster notes; track slices: the cluster track is flagged at 0.5 (3 of 6 pairs).
The composition's serialization and all song-level registry values are identical before and after. A uniform
piece flags nothing; `melody.range_usage` bar slices (four melody notes each) are all unknown and never
flagged while the song value is known. Reference song (`reference_trance`, 170 slices): one metric over all
slice kinds takes about 0.5-0.9 s in Debug. Oracle: bar and track slices of three pitch metrics on two
fixtures recomputed with the oracle's own pitch family on sliced dumps (0 mismatches), plus bar deviations from
the median.
the median.

### Calibration (MG-273)

Style-specific target distributions, held-out coverage, two-sided calibrated fit and sensitivity sweeps over the
symbolic metrics are documented in [calibration.md](../../reference/metrics/README.md#metric-calibration-mg-273-mgcalibrationv1). The MG-261 advisory style table is unchanged;
reference pieces are synthetic originals, not a corpus, and carry no human ratings.

### Multiobjective ranking (MG-274)

Pareto fronts, unknown-objective policies, preference score inside fronts and a diversity archive over metric
vectors are documented in [Multiobjective ranking](../../reference/metrics/README.md#multiobjective-ranking-mg-274-mgrankingv1). The round-1 composite score and weight profiles are unchanged.

### Catalog target (MG-275)

The round-2 target of at least 100 distinct meaningful metrics is met and enforced: 110 registered, 110 unique IDs,
106 distinct after transitively merging the metrics the catalog declares `high-overlap` (4 pairs; `shared-input`
does not merge). Every metric carries formula, units, direction (never `better`), advisory bounds, confidence rule,
unknown rule, overlap, fixtures and a source statement (register ids per family, original implementation), and is
known on at least one reference or calibration fixture. CTest `core.metric_catalog_target` (`metric_tool
catalog-check`, every preset) fails below 100, on any field gap or on an id named nowhere in `tests/`; six baseline
metrics are named only by the frozen baseline oracle and are listed as such. Summary and merged groups: generated
[metric-catalog.md](../../../../tests/resources/generated/reference/metrics/metric-catalog.md#catalog-target-mg-275). Metric values are estimates of measurable properties,
not claims of quality.

### Evaluation visualization (MG-276)

The studio Evaluation dock shows the self-similarity heatmap, tension and energy curves, a per-track metric
breakdown and candidate differences, with JSON/CSV export; computation is Qt-free in mg_core. See
[Evaluation visualization](../../reference/metrics/README.md#evaluation-visualization-mg-276-mgevaluation_viewv1).

## Metric validity study (MG-287)

> **No human rating exists.** Metric-versus-human correlation and inter-rater reliability are **blocked** until the
> owner-run study (MG-285) produces consented ratings. The tooling for them is implemented and verified on
> synthetic data only. Everything below is evidence that needs no listener, measured on original constructed
> material; none of it shows that a metric tracks what listeners hear.

Data: [validity-study.json](../../../../tests/regression/benchmarks/validity-study.json), reproduced exactly by CTest `metrics.validity_report`
(`validity_tool check`). Code: `include/midigenesis/analysis/metric_validity.h`.

Studied metrics: the preregistered outcomes O1 `harmony.cadence_coverage`, O2 `longform.final_resolution`, O3
`longform.energy_arc_fit`, O4 `melody.phrase_development`, O5 `interval.gap_fill`, and the critique-fitness metrics
`melody.leap_recovery`, `harmony.chord_tone_ratio`, `rhythm.accent_alignment`. Material: the 36 original MG-273
synthetic reference pieces (three styles; not a corpus, not copied music) and the MG-286 tuning-set report.

### 1. Human correlation and reliability (tooling ready, study blocked)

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

### 2. Invariance (expectations stated before the run)

Tempo x 1.3 and velocity x 0.82 (MG-273 sweeps, step 3). Expectation: every studied metric unchanged
(|change| <= 1e-9), except `rhythm.accent_alignment` under velocity scaling (<= 0.05).

Result: all metrics with known values meet the expectation; `rhythm.accent_alignment` moves by up to 0.046 under
velocity scaling (within its tolerance). **`longform.energy_arc_fit` (O3) is unknown on all 36 reference pieces**, so
neither invariance nor known-groups validity can be assessed for it on this material (counted as failures).

### 3. Known groups: original versus seeded pitch shuffle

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

### 4. Gaming sensitivity (single-metric random-mutation search)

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

### 5. Rank stability of the MG-286 arm ranking (tuning set)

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

### Failures (11) and limitations

The JSON lists every failure: O3 unknown (2 invariance rows, 1 known-groups row), three known-groups failures (O4,
O5, leap recovery), two gameable metrics, and the unstable rankings for O1, O4 and O5 (bootstrap agreement below
0.8). Limitations: synthetic constructed material only; one degradation type; a weak optimiser (a stronger one could
inflate metrics marked resistant); rank stability on exploratory tuning data; no claim about listeners. Per the decision
recorded with register entry S042, no metric may serve as a quality proxy unless listener correlation is shown,
and none has been: all studied metrics remain diagnostic.

Sources: S040 (Hayes and Krippendorff 2007), S042 (Theis et al. 2015), S115 (Efron 1979), S117 (Spearman 1904), S118 (Kendall 1938), S119
(Cronbach and Meehl 1955: construct validity and known-groups reasoning).

### Updated by MG-290 (research iteration 1)

The JSON report was regenerated after the MG-286 benchmark re-run (inline-form fix). Sections 2-4 are unchanged (same
36 reference pieces). Section 5 changed: with 87-90 complete cases instead of 78, bootstrap agreement is O1 0.55, O2
1.00, O3 **0.51** (was 0.93), O4 **0.81** (was 0.55), O5 0.49 (was 0.78). The statement "only the O3 ranking is
stable" above no longer holds: O4 is now the only stable full ranking, and the O3 ordering flips between the
near-tied arms A1 and A2. The failure count stays 11 (rankings O1, O3, O5 now unstable). Backlog RB-010 proposes
pairwise stability instead of full-ranking agreement; see [round2-iteration-1.md](../research/round2-iteration-1.md).

### Updated by MG-894 (section ENERGY velocity factor)

The JSON report was regenerated (`validity_tool run . --out tests/regression/benchmarks/validity-study.json`)
after the round-2 comparative benchmark was re-run on the MG-894 build (velocities only; see the MG-894 note in
round2-comparative-tuning.md). Sections 2-4 are unchanged. Section 5 bootstrap agreement: O1 0.55, O2 1.00, O3 **0.36**
(was 0.51), O4 **0.88** (was 0.81), O5 **0.41** (was 0.49); O3 mean seed rank agreement 0.78 (was 0.56). O4 stays the
only stable full ranking and the unstable rankings are still O1, O3 and O5; the O3 ranking now places A3 before A0 (A3, A0, A2, A1). No
statement of the MG-290 update above changes.

## Round-1 benchmark audit (MG-141)

Written in round 1 by a script (`scripts/benchmark_audit.py`, removed 2026-12-05 with MG-867) from `tests/regression/benchmarks/round1-baseline.json`. Nothing
renews or checks this section any more; it stays as it was then.
Fixture set: 30 preset songs (seeds 2026, 7, 99) plus the reference song; 39 baseline metrics; 118 baseline strategies. Every number below is a measurement of this fixture set. None of it is a judgement of musical quality, and metric values are not taste.

Round-1 metric values are normalised to 0..1 where higher means more of the measured property, not better.

### Metrics

| Metric | Category | Unknown on | Min | Max |
|---|---|---|---|---|
| `harmony.scale_alignment` | harmony | 0/31 | 0.914 | 1.000 |
| `harmony.chord_tone_ratio` | harmony | 0/31 | 0.421 | 1.000 |
| `harmony.dissonance_rate` | harmony | 0/31 | 0.047 | 0.345 |
| `harmony.cadence_strength` | harmony | 0/31 | 0.714 | 1.000 |
| `harmony.harmonic_rhythm_regularity` | harmony | 0/31 | 1.000 | 1.000 |
| `harmony.voice_leading_smoothness` | harmony | 3/31 | 0.276 | 0.842 |
| `harmony.chromaticism` | harmony | 0/31 | 0.000 | 0.800 |
| `melody.stepwise_ratio` | melody | 0/31 | 0.157 | 0.884 |
| `melody.leap_recovery` | melody | 0/31 | 0.081 | 0.857 |
| `melody.motif_recurrence` | melody | 0/31 | 0.029 | 0.962 |
| `melody.contour_variety` | melody | 0/31 | 0.059 | 0.604 |
| `melody.range_usage` | melody | 0/31 | 0.417 | 1.000 |
| `melody.pitch_entropy` | melody | 0/31 | 0.581 | 0.780 |
| `melody.interval_entropy` | melody | 0/31 | 0.525 | 0.960 |
| `melody.phrase_development` | melody | 0/31 | 0.000 | 0.517 |
| `rhythm.syncopation` | rhythm | 0/31 | 0.625 | 0.881 |
| `rhythm.meter_coherence` | rhythm | 0/31 | 0.018 | 0.284 |
| `rhythm.diversity` | rhythm | 0/31 | 0.515 | 0.842 |
| `rhythm.density_consistency` | rhythm | 0/31 | 0.000 | 0.912 |
| `rhythm.groove_consistency` | rhythm | 0/31 | 0.195 | 0.876 |
| `rhythm.accent_alignment` | rhythm | 0/31 | 0.405 | 0.871 |
| `arrangement.register_collisions` | arrangement | 0/31 | 0.097 | 0.493 |
| `arrangement.role_separation` | arrangement | 0/31 | 0.292 | 1.000 |
| `arrangement.density_balance` | arrangement | 0/31 | 0.244 | 0.843 |
| `arrangement.instrumentation_coverage` | arrangement | 0/31 | 1.000 | 1.000 |
| `arrangement.section_contrast` | arrangement | 0/31 | 0.005 | 1.000 |
| `arrangement.polyphony` | arrangement | 0/31 | 0.176 | 1.000 |
| `longform.energy_arc_fit` | longform | 0/31 | 0.107 | 1.000 |
| `longform.theme_recurrence` | longform | 0/31 | 0.375 | 1.000 |
| `longform.final_resolution` | longform | 0/31 | 1.000 | 1.000 |
| `longform.repetition_balance` | longform | 0/31 | 0.000 | 0.246 |
| `longform.transition_smoothness` | longform | 0/31 | 0.352 | 0.993 |
| `longform.tension_resolution` | longform | 0/31 | 0.714 | 1.000 |
| `longform.form_balance` | longform | 0/31 | 0.636 | 0.857 |
| `expression.velocity_range` | expression | 0/31 | 0.244 | 0.465 |
| `expression.velocity_arc` | expression | 0/31 | 0.043 | 0.663 |
| `expression.microtiming` | expression | 0/31 | 1.000 | 1.000 |
| `expression.articulation_variety` | expression | 0/31 | 0.214 | 1.000 |
| `expression.dynamic_arc_fit` | expression | 0/31 | 0.863 | 1.000 |

### Redundancy candidates (|r| >= 0.95, >= 8 jointly known songs)

| Metric A | Metric B | r | n |
|---|---|---|---|
| `melody.stepwise_ratio` | `melody.interval_entropy` | -0.976 | 31 |
| `rhythm.syncopation` | `rhythm.meter_coherence` | -0.984 | 31 |

Constant over the fixture set: `harmony.harmonic_rhythm_regularity`, `arrangement.instrumentation_coverage`, `longform.final_resolution`, `expression.microtiming`.
Pairs with fewer than 8 jointly known songs (not assessed): 0.

### Near-duplicate strategy candidates (cosine >= 0.98 on pitch-class and onset-interval profiles, same role)

Fingerprints already differ for every pair (round-1 `test_catalog`); these pairs differ in output but have very similar pitch and rhythm profiles on the shared fixture input.

| Strategy A | Strategy B | Role | Pitch-class cos | Onset-interval cos |
|---|---|---|---|---|
| `arp_converge` | `arp_diverge` | arpeggio | 0.999 | 1.000 |
| `arp_converge` | `arp_down` | arpeggio | 0.999 | 1.000 |
| `arp_converge` | `arp_downup` | arpeggio | 0.985 | 1.000 |
| `arp_converge` | `arp_evolving` | arpeggio | 0.998 | 1.000 |
| `arp_converge` | `arp_random` | arpeggio | 0.991 | 1.000 |
| `arp_converge` | `arp_up` | arpeggio | 0.999 | 1.000 |
| `arp_converge` | `arp_updown` | arpeggio | 0.985 | 1.000 |
| `arp_diverge` | `arp_down` | arpeggio | 0.999 | 1.000 |
| `arp_diverge` | `arp_downup` | arpeggio | 0.986 | 1.000 |
| `arp_diverge` | `arp_evolving` | arpeggio | 0.996 | 1.000 |
| `arp_diverge` | `arp_random` | arpeggio | 0.990 | 1.000 |
| `arp_diverge` | `arp_up` | arpeggio | 0.997 | 1.000 |
| `arp_diverge` | `arp_updown` | arpeggio | 0.986 | 1.000 |
| `arp_down` | `arp_downup` | arpeggio | 0.985 | 1.000 |
| `arp_down` | `arp_evolving` | arpeggio | 0.997 | 1.000 |
| `arp_down` | `arp_random` | arpeggio | 0.991 | 1.000 |
| `arp_down` | `arp_up` | arpeggio | 0.999 | 1.000 |
| `arp_down` | `arp_updown` | arpeggio | 0.985 | 1.000 |
| `arp_downup` | `arp_evolving` | arpeggio | 0.984 | 1.000 |
| `arp_downup` | `arp_up` | arpeggio | 0.984 | 1.000 |
| `arp_downup` | `arp_updown` | arpeggio | 1.000 | 1.000 |
| `arp_evolving` | `arp_random` | arpeggio | 0.983 | 1.000 |
| `arp_evolving` | `arp_up` | arpeggio | 0.997 | 1.000 |
| `arp_evolving` | `arp_updown` | arpeggio | 0.984 | 1.000 |
| `arp_random` | `arp_up` | arpeggio | 0.990 | 1.000 |
| `arp_up` | `arp_updown` | arpeggio | 0.984 | 1.000 |
| `chord_tone_weighted` | `crab_canon` | lead | 0.981 | 1.000 |
| `drums_breakbeat` | `drums_half_time` | drums | 0.994 | 0.989 |
| `drums_breakbeat` | `drums_rock` | drums | 0.996 | 0.999 |
| `drums_half_time` | `drums_rock` | drums | 0.988 | 0.994 |
| `fourier_contour` | `markov_order1` | lead | 0.980 | 1.000 |
| `fourier_contour` | `recaman_melody` | lead | 0.984 | 1.000 |
| `fourier_contour` | `van_der_corput_melody` | lead | 0.987 | 1.000 |
| `kolakoski_rhythm` | `look_and_say_density` | lead | 0.981 | 0.982 |
| `levy_flight_melody` | `pink_noise_melody` | lead | 0.990 | 1.000 |
| `lsys_algae_rhythm` | `rossler_melody` | lead | 0.987 | 1.000 |
| `norgard_infinity_series` | `van_der_corput_melody` | lead | 0.987 | 1.000 |
| `recaman_melody` | `shepard_ascent` | lead | 0.993 | 1.000 |
| `recaman_melody` | `van_der_corput_melody` | lead | 0.989 | 1.000 |
| `shepard_ascent` | `van_der_corput_melody` | lead | 0.986 | 1.000 |

Strategies with no notes on the fixture input: none.

### Known gaps (measured)

- 2 metric pair(s) move together (|r| >= 0.95); weighting both double-counts one property.
- 4 metric(s) take a single value across all 31 songs and do not discriminate on this set.
- 40 strategy pair(s) have near-identical pitch and rhythm profiles on the fixture input.
- Composite scores span 0.505..0.858 over the fixture set; this range says nothing about listener preference.
- The strategy profiles are order-insensitive (pitch-class and onset-interval histograms), so strategies that differ mainly in note order (for example arpeggio directions) look alike here; order-aware descriptors are round-2 metric work (MG-259, MG-266).

## Round-2 comparative benchmark on the tuning prompts (MG-286)

> **What this is:** differences in registered conformance metrics between the offline arms of the frozen
> preregistration, measured on the 30 original **tuning** prompts (P001..P030) x 3 seeds (2026, 7, 99).
> **What this is not:** a measure of musical quality, a listener judgement, the preregistered confirmatory analysis
> (that runs on the sealed holdout in the owner-run final evaluation, not run), or a comparison with any other
> product.

> **Updated by MG-290.** The JSON report was regenerated after the inline-form planner fix (research iteration 1).
> The tables and findings below are the MG-286 run, preserved at revision `db37450`; the current numbers and the
> before/after deltas are in [Updated by MG-290](#updated-by-mg-290-research-iteration-1) and
> [round2-iteration-1.md](../research/round2-iteration-1.md).

Data: [round2-comparative-tuning.json](../../../../tests/regression/benchmarks/round2-comparative-tuning.json) (deterministic; recomputed and partly
regenerated by CTest `benchmark.comparative_report`). Code: `include/midigenesis/evolution/comparative_benchmark.h`,
tool `tests/tools/compare_tool.cpp`. Statistics: MG-285 `mg::stats` (Wilcoxon signed-rank, exact p; Holm over the
12 preregistered primary cells; matched-pairs rank-biserial r; percentile bootstrap, 10 000 resamples, seed
20261130).

**What `accepted` means in the data file.** In a cell, `accepted` counts the refinement proposals the search kept. It is
not a number of accepted songs, and arms without refinement have 0. Inside `turns` (cells of model arms), `accepted` is a
yes/no value: this plan answer passed its checks.

### Arms

| Arm | Status | Implementation in this run |
|---|---|---|
| A0 procedural baseline | run | round-1 path: prompt compiler -> algorithmic planner -> song request -> `composeSong` |
| A2 advanced algorithms (A1 without critique) | run | same plan as round-1 plan JSON -> MGL migration 0 -> 1 -> MGL compiler (round-2 path) |
| A1 critique / evolution | run | A2 + offline critique-guided refinement (MG-281), 24 proposals per cell |
| A3 A1 without MGL planning | run | direct preset request + the same refinement, 24 proposals per cell |
| Local LLM (Qwen via LM Studio) | **blocked** | no owner-enabled local endpoint or model; no call made |
| Claude direct MGL | **blocked** | no owner consent, credentials or budget; no call made |
| Claude tool orchestration | **blocked** | no owner consent, credentials or budget; no call made |
| A4 (A1 + Claude planner) | **blocked** | as above; A4 vs A1 counts as p = 1 in the Holm family |

Mock providers are protocol tests and never appear as results.

Matched budget: both critique arms received exactly 24 proposals in every cell that generated (A1 78/78, A3 90/90).
The critique fitness is the mean of four conformance metrics (melody.leap_recovery, interval.gap_fill,
harmony.chord_tone_ratio, rhythm.accent_alignment); it contains **O5 interval.gap_fill**, so A1/A3 gains on O5 are
partly by construction. No primary outcome is in the fitness.

### Cost and time

Cost: 0 USD, 0 tokens, 0 network calls (offline arms only). Wall time on the development machine (Windows x64,
Release build; indicative, not deterministic, not checked):

| Arm | Cells | Evaluations | Median ms per cell | Total ms |
|---|---|---|---|---|
| A0 | 90 | 78 | 30 | 2 442 |
| A1 | 90 | 1 099 | 548 | 45 762 |
| A2 | 90 | 78 | 33 | 2 775 |
| A3 | 90 | 1 507 | 1 170 | 85 946 |

Evaluations count fitness evaluations (A0/A2: one metric pass per generated cell).

### Results (paired differences treatment - reference; 78 complete pairs, 12 excluded)

| Comparison | Outcome | Mean diff | r [95% CI] | p (exact) | Holm |
|---|---|---|---|---|---|
| A1 vs A0 | O3 energy arc fit (primary) | -0.146 | -0.999 [-1.000, -0.996] | 1.3e-23 | rejected |
| A1 vs A0 | O4 phrase development | +0.238 | +0.875 [+0.746, +0.968] | 4.4e-14 | exploratory |
| A1 vs A0 | O5 gap fill | +0.034 | +0.747 [+0.554, +0.901] | 6.5e-10 | exploratory |
| A2 vs A1 | O3 energy arc fit (primary) | +0.016 | +0.020 [-0.327, +0.342] | 0.91 | not rejected |
| A2 vs A1 | O4 phrase development | +0.023 | +0.607 [+0.300, +0.869] | 4.4e-4 | exploratory |
| A2 vs A1 | O5 gap fill | -0.021 | -0.946 [-1.000, -0.822] | 1.9e-11 | exploratory |
| A3 vs A1 | O3 energy arc fit (primary) | +0.138 | +0.958 [+0.870, +1.000] | 1.0e-18 | rejected |
| A3 vs A1 | O4 phrase development | -0.238 | -0.873 [-0.965, -0.742] | 5.3e-14 | exploratory |
| A3 vs A1 | O5 gap fill | -0.031 | -0.673 [-0.847, -0.462] | 4.9e-8 | exploratory |

O1 (cadence coverage, primary) and O2 (final resolution) could not be compared: they are **unknown for every A1
and A2 piece** because the MGL path compiles migrated round-1 plans without a harmony block and therefore without a
chord map. All 90 pairs of each O1/O2 comparison are excluded and counted; the O1 Holm cells are not run (p = 1).

Read literally, and only on the tuning set: the MGL-path arms (A1) score **lower** than the round-1 path (A0) on the
energy-arc conformance metric and higher on phrase development; removing critique iteration (A2) changes O3 by an
amount indistinguishable from zero; removing MGL planning (A3) raises O3 and lowers O4. These are properties of the
metrics on these pieces, not statements about how the music sounds. The direction of A1 vs A0 on O3 is opposite to
preregistered hypothesis H2; that hypothesis is tested only on the holdout.

### Findings to act on (engineering, not quality)

1. **Planner failure on inline form presets.** For P005, P008, P010 and P016 (all three seeds), the round-1
   algorithmic planner (`ai::planFromConstraints`) throws `gen.unknown_form` because the chosen preset declares an
   inline form (`intro:16,groove1:32,...`) that `gen::formTemplate` does not accept. A0, A1 and A2 cells for those
   prompts fail (36 cells, recorded with the error, excluded from pairs); A3 is unaffected. The fix belongs in
   `src/ai` and was out of scope here.
2. **No chord map on the MGL path.** Pieces compiled from migrated plans have no chord events, so every
   chord-dependent metric is unknown for A1/A2. The preregistered primary outcome O1 cannot be evaluated for A1
   until the migration or the planner supplies harmony.

### Held-out final evaluation (owner-run, not run)

`compare_tool final-evaluation docs/lab/engineering/protocol/prompts/holdout.json --confirm-sealed-run --out <file>` reads the
holdout file only after its LF-normalised SHA-256 equals `holdout_sha256` of the frozen preregistration v1, and only
for a set labelled `holdout`. Development runs refuse a holdout set (`bench.sealed`). No test and no development run
reads the holdout file. The owner runs the final evaluation once, after any tuning is finished, and the results then
feed the preregistered analysis together with the human study (MG-285).

### Limitations

The JSON report lists them in full: exploratory tuning-set results; conformance metrics are estimates, not quality;
fitness overlap with O5; arm mapping is an operationalisation with today's code (A0 is not the frozen round-1
binary); O6 and A4 not run; real-model arms blocked; failed and unknown cells excluded and counted; single-machine
timing.

### Updated by MG-290 (research iteration 1)

Finding 1 is fixed: `gen::formTemplate` resolves inline form lists, so the planner plans every catalogue preset
(test `core.planner_inline_forms`). Re-run with the unchanged configuration (tuning set only): form-lookup failures
36 -> 0; failed cells A0 12 -> 0, A1 12 -> 3, A2 12 -> 3. The 6 remaining failures are a newly exposed MGL compile
refusal for P010 (`choir` on a chords track; backlog RB-013, needs `src/mgl`). Primary O3 results after the re-run:
A1 vs A0 87 pairs, mean difference -0.152, r -0.920, Holm rejected (direction still opposite to H2); A2 vs A1 +0.014,
p 0.57, not rejected; A3 vs A1 +0.152, r +0.930, Holm rejected. Finding 2 (no chord map; O1/O2 unknown for A1/A2) is
unchanged and reported (RB-002). Full before/after table: [round2-iteration-1.md](../research/round2-iteration-1.md);
machine-checked record: [round2-backlog.json](../../../../tools/repo_check/data/research/round2-backlog.json).

### Updated by MG-894 (section ENERGY velocity factor)

MG-894 makes a section `ENERGY e` scale every note velocity by (0.6 + 0.4 e) / 0.8, as the MGL grammar says, so the
arms that compile MGL plans with section energies other than 0.5 changed velocities only. The JSON report was
regenerated with the unchanged configuration (tuning set only, seeds 2026, 7, 99, budget 24, 10000 resamples):
197 of 360 cells changed, every comparison outcome (O3, O4, O5) and every Holm decision is unchanged. Primary O3
after the re-run: A1 vs A0 87 pairs, mean difference -0.151, r -0.923, Holm
rejected; A2 vs A1 +0.012, p 0.26, not rejected; A3 vs A1 +0.151, r +0.955,
Holm rejected.

## Performance and memory

All numbers below were measured on one machine with `bench_tool` (tests/tools/bench_tool.cpp).
Raw JSON is in `.autonomy/evidence/MG-124/` and `.autonomy/evidence/MG-075/`. Nothing here is
estimated or extrapolated. Results on other hardware will differ.

### Machine

| Item | Value |
|---|---|
| CPU | Intel Core i9-14900K |
| RAM | 64 GB |
| Disk | Samsung SSD 9100 PRO 4 TB (NVMe) |
| GPU | NVIDIA RTX A6000 (not used: every engine runs on the CPU) |
| OS | Windows 11 Pro 10.0.26300 x64 |
| Build | MSVC 19.51 Release (`/O2`), Qt 6.11.1 |

### Reference song pipeline (MG-124)

Command: `bench_tool pipeline 30 <dir>`. Each of the 30 runs composes the 160-bar
progressive-trance reference song (128 BPM, D minor; about 5 minutes of music, 6,963 notes) with a
different seed. It then analyses the song, renders a 44.1 kHz stereo WAV, exports the full
production bundle, and re-reads the exported MIDI. Times are wall clock per run.

| Stage | p50 | p95 | max |
|---|---|---|---|
| Compose (algorithmic, single thread) | 7.4 ms | 18.1 ms | 19.4 ms |
| Analysis (39 metrics + composite score) | 20.9 ms | 48.7 ms | 52.3 ms |
| WAV render (original oscillator synth) | 1.55 s | 3.40 s | 5.18 s |
| Full bundle export (MIDI, per-track, variations, WAV, MusicXML, JSON, hashes) | 1.69 s | 3.75 s | 3.76 s |
| MIDI re-read of the exported file | 1.3 ms | 2.4 ms | 4.9 ms |

**Memory:** the process peak working set was 272 MiB over the 30 runs. The working set at the
end was 15 MiB, against 12.7 MiB at start.

**Load during this run:** three other compilers were building the project at the same time.
The p95 and max values therefore include contention. The p50 values are the representative
figures.

### Earlier measurements (MG-075)

- Composing the reference song alone, Release, 50 runs: p50 8.63 ms, p95 9.06 ms. This run had no
  concurrent load.
- Worker-protocol round trip against the **mock** worker: p50 53.7 µs. This is IPC overhead only
  and says nothing about model inference speed. No real model is approved or installed.

### Not measured

- Neural or LLM inference latency: no model is approved, so there is nothing real to measure.
- Studio frame times on very large projects, and memory under long editing sessions.
- Other CPUs, GPUs and laptops.

### Reproduce

```powershell
cmake --build --preset windows-msvc-release
$env:PATH = "C:\Qt\6.11.1\msvc2022_64\bin;$env:PATH"
build\windows-msvc\Release\mg_qt_tests.exe bench_tool pipeline 30 $env:TEMP\mg-bench
build\windows-msvc\Release\mg_qt_tests.exe bench_tool compose 50
```

### Core workload profile and budgets (MG-289)

Tool: `profile_tool` (`tests/tools/profile_tool.cpp`, Qt-free, links `mg_core` only plus Windows `psapi`).
Baseline: `tests/regression/benchmarks/perf-baseline-v1.json` (Release, measured 2026-11-30 on the machine in the table above:
Intel Core i9-14900K, 32 logical processors, 64 GB, Windows 11 Pro build 26300, MSVC 19.51 (`_MSC_FULL_VER`
195136260)). Raw check outputs are in `.autonomy/evidence/MG-289/measurements/`.

**Method.** Each workload runs in its own child process: warm-up runs (not counted), then timed repetitions with a
steady clock. Every repetition must produce the same output hash, or the measurement is rejected. Percentiles use the
nearest rank: p-th = sorted[ceil(p x n) - 1]. Peak memory is the child's peak working set and peak private bytes, so
it includes the fixed start-up footprint, which is reported separately as `idle`. Throughput = notes / p50.
Baseline: 3 warm-ups + 30 repetitions per workload (10 repetitions if a probe run exceeds 1 s).

**Load during the baseline:** 54 compiler, link, MSBuild and ctest processes from other agents were running. p95 and
max include that contention; p50 is the representative figure. Results on other hardware will differ.

| Workload | Notes | p50 | p95 | Peak WS | Notes/s at p50 |
|---|---|---|---|---|---|
| `compose_reference` (160-bar reference song) | 6,970 | 9.28 ms | 9.87 ms | 7.5 MiB | 750,722 |
| `compose_short` (24-bar synthwave) | 1,037 | 0.93 ms | 1.00 ms | 6.0 MiB | 1,113,976 |
| `mgl_compile_reference` (parse + compile) | 325 | 0.58 ms | 0.66 ms | 6.3 MiB | 563,845 |
| `mgl_compile_corpus_song` (five-minute song) | 7,311 | 14.94 ms | 26.44 ms | 10.0 MiB | 489,357 |
| `metrics_baseline_reference` (39 metrics) | 6,970 | 21.76 ms | 23.87 ms | 6.6 MiB | 320,340 |
| `metrics_registry_reference` (all registered metrics incl. audio preview) | 6,970 | 1,913 ms | 1,955 ms | 85.1 MiB | 3,643 |
| `evolve_small` (population 4, 2 generations) | 1,024 | 5.13 ms | 5.43 ms | 7.1 MiB | 199,715 |
| `midi_roundtrip_reference` (export + parse + import) | 6,970 | 3.32 ms | 3.61 ms | 7.9 MiB | 2,102,057 |
| `regression_library_hand_cases` (16 MG-288 cases, all metrics) | 1,112 | 898 ms | 920 ms | 14.4 MiB | 1,238 |
| `idle` (start-up footprint) | 0 | - | - | 4.4 MiB | - |

**Cost:** 0 provider calls, 0 tokens, 0 money (measured: every workload is offline `mg_core` code and the profiler
links no network code).

**Budgets.** Statistic: the median, because it is robust to the occasional slow repetition on a shared machine.
- *Ceiling tier (default gate, CTest `perf.ceiling`, all presets):* 1 warm-up + 3 repetitions. p50 <= M x baseline
  p50 + 2 s, with M = 100 for optimized builds and M = 1000 for Debug. Peak working set <= 4 x baseline + 512 MiB.
  The measured Debug/Release p50 ratio is at most 25.7 (`debug-release-ratio.txt`), so the Debug ceiling leaves about
  39x headroom for load. This tier catches order-of-magnitude regressions and hangs, not small slow-downs.
- *Tight tier (opt-in, Release only):* 2 warm-ups + 15 repetitions. p50 <= 1.5 x baseline + 5 ms, p95 <= 2.5 x
  baseline p95 + 10 ms, peak working set <= 1.5 x baseline + 32 MiB. Enable it with
  `cmake --preset windows-msvc -DMIDIGENESIS_PERF_BUDGETS=ON`, then `ctest --preset windows-msvc-release -L perf`. On an
  unoptimized build the tool refuses this tier (exit 2) and never reports a pass. It passed on the baseline machine
  (`check-tight-release.txt`).
- The `idle` workload has a memory budget only.

**Not measured (no number is given):**
- Provider orchestration (Claude or a compatible HTTPS provider, MCP tool loop). It is not part of `mg_core` and
  needs explicit opt-in, credentials and spend approval. No real-model run was performed.
- Optional local inference on the NVIDIA RTX A6000. No local model is approved or installed, and every profiled engine
  runs on the CPU.

**Reproduce / new baseline (never overwrites):**

```powershell
cmake --build --preset windows-msvc-release --target profile_tool
build\windows-msvc\Release\mg_core_tests.exe profile_tool check . --tier ceiling
build\windows-msvc\Release\mg_core_tests.exe profile_tool baseline . --out tests\regression\benchmarks\perf-baseline-v2.json --revision <sha> --load-note "<load>"
```
