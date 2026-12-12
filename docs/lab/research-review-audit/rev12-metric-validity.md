# REV-12: what each metric measures, and what we do not know

Review item: `docs/lab/research-review.md:443` (REV-12, P1, Research). Acceptance: document what each metric measures,
its sensitivity, invariance, specificity, unknowns and format loss, with no aesthetic inference.

Status: research audit, read-only. Written 2026-12-09 from the research/paper worktree. Nothing was built or run.
No registered entry text was changed. No result of the current exploratory runs is used or predicted here.
Completed 2026-12-09 (second pass): section 8 adds the per-metric register (unit, invariance to transposition, tempo
and instrument, blind spots, MIDI export loss, guard or quality use) for every metric the manuscript, the RC1
entries and the CS-1 endpoints name, plus a coverage line (section 8.7). Proposed manuscript wording is in
rev12-manuscript-proposals.md (research/paper:docs/lab/research-review-audit/rev12-manuscript-proposals.md). Items that need RC1 outputs are marked post-run.

## 1. Sources read

- Registry and cards: `src/analysis/metric_registry.cpp`, `include/midigenesis/analysis/metric_registry.h`,
  `src/analysis/metric_catalog.cpp`, `src/analysis/metric_families.h`.
- Family files: `src/analysis/metric_{pitch,interval,harmonic,voice,tension,rhythm,groove,texture,form,development,
  expressive,audio,song,seam}.cpp`.
- Declared relations (invariances): `src/analysis/metric_relations_data.cpp` (MG-712, frozen by the E41 entry hash).
- SMF writer and reader: `src/midi/smf.cpp`.
- Earlier evidence: `docs/lab/engineering/metrics-studies/validity-study.md` (MG-287), `docs/lab/paper/experiments.md`
  X6, `docs/lab/paper/manuscript.md` (sections 3.7, 8, E.7).
- Registered entries: `docs/lab/round6/experiments-r6.md` E07, E09, E10, E17, E41, E43, E44, E59, E64 (text only).
- Run plan: `docs/lab/round7/run-readiness-matrix-2026-12-08.md`, `docs/lab/round7/baseline-readiness-note.md`.
- E64 contract: `specs/818-mg-818-e64-x6b-metric-null-control-and-graded-perturbat/spec.md`.
- Validity sets: `tests/r7/validity_sets/validity_sets.cmake` (critique and checker sets; no metric validity data).
- Second pass (section 8): `docs/metrics/metric-registry.json` (kind and units of all 124 metrics);
  `src/analysis/metric_relations_data.cpp:146-286` (per-metric relation cells); `src/analysis/analysis.cpp:636-671`
  (composite weights); `src/analysis/brief_adherence.cpp:697-783` (R6-007 verdict);
  `src/analysis/metric_families.h:32-34`, `src/analysis/metric_development.cpp:213-224` (melody lines); `src/midi/smf.cpp:438-450` (role inference);
  `tools/evidence/entries/e03.cpp:123-170` (E03 measures); the 42 "Primary metric" lines of
  `docs/lab/round6/experiments-r6.md` (text only); `docs/lab/research-review-audit/rev14-new-study-protocol-draft.md`
  sections 4 and 10 (P, D_lock, E, scope checks); `docs/lab/paper/candidate-studies.md:290-293`;
  `docs/lab/paper/findings-backlog.md:91-110`; [rev12-construct-checks.md](rev12-construct-checks.md).

## 2. Facts that hold for every metric

- **Interpretation is fixed.** Every card carries "diagnostic, not quality"
  (`include/midigenesis/analysis/metric_registry.h:39`). A card with any other text fails the catalog check
  (`src/analysis/metric_registry.cpp:53`).
- **No direction says "better".** The catalog rejects a direction that contains the word
  (`src/analysis/metric_catalog.cpp:59`). Target ranges are advisory and genre-neutral by declaration
  (`metric_registry.h:95`). No range is fitted to listeners.
- **Unknown is not zero.** A metric with too little input returns unknown with confidence 0
  (`metric_registry.h:128`, `metric_registry.cpp:24`). Confidence is a sample-size ramp, such as min(1, n / 64).
  It is not a reliability estimate.
- **The construct field is self-declared.** Every card's construct is the text "estimates: " plus the metric's own
  direction (`metric_registry.cpp:259`). It restates the formula. It is not an external construct definition.
- **Evidence status.** Only five cards are `checked`, all from X6 (`metric_registry.cpp:231-247`). Three carry a
  recorded failure note and stay `unchecked` (`metric_registry.cpp:248-253`). Every other card says "no validity check
  recorded" (`metric_registry.cpp:260-262`).
- **Inventory.** The current registry has 124 metrics (39 baseline plus 85 in 14 later families;
  `docs/metrics/metric-registry.json`). The manuscript cites 110 from an unpinned inventory, and 39 reachable by the
  pinned CLI (`docs/lab/paper/manuscript.md:290`, `:825`). The count gap is an inventory difference, not a finding.
- **No listener evidence exists.** MG-287 states that nothing it measured shows a metric tracks what listeners hear
  (`docs/lab/engineering/metrics-studies/validity-study.md:3-6`). No human study was run.

**No aesthetic inference (all metrics).** A higher or lower value, a value inside or outside the advisory range, a
pass on a construct check, or a composite rank says nothing about how good a song sounds. This holds for every line
below, and each family repeats it.

## 3. Input levels and what SMF export loses

Metrics read the in-memory `Composition` (notes, tracks, chord map, sections, key, tempo and meter maps, motifs,
metadata). The audio family renders a preview and reads the samples. MGL is compiled to a `Composition` first. So MGL
fields that the compiler does not realise are invisible to every metric.

The SMF writer (`src/midi/smf.cpp:346-436`) and reader keep or lose these fields:

| Field | SMF export | Re-import | Metrics that read it |
|---|---|---|---|
| Note pitch, onset, duration | kept | kept | most |
| Note velocity | clamped 1..127 (`smf.cpp:427`) | kept | expression, expressive, accent, groove, energy terms |
| Same-key overlaps in one track | resolved, durations change (`smf.cpp:424`, V2 and later) | as written | duration, polyphony, overlap metrics |
| Tempo and meter maps | kept (V3 skips an undeclared default tempo) | kept | expressive.tempo_deviation, grids |
| Key and key changes | key signature; a non-major/minor mode is approximated unless V3 adds "mg:key" (`smf.cpp:365-373`) | kept with the same limit | keyrel metrics (scale, chromaticism, cadence, tension.key_distance, voice.unresolved_tendency) |
| Section starts and labels | marker per section (`smf.cpp:378`) | section per marker; type = label without trailing digits (`smf.cpp:615-622`) | section, seam, song, form metrics |
| Section planned energy and tension | not written | default 0.5 (`include/midigenesis/core/score.h:73-74`) | longform.energy_arc_fit, expression.dynamic_arc_fit, song.energy_curve_fit, tension.curve_correlation |
| Chord map | not written | not filled | every chord-map metric (harmony baseline and harmony.ext, longform cadence and resolution, song melody-fit guards) |
| Motif records and note motif tags | not written | not filled | longform.theme_recurrence |
| Track role | track name only | role inferred from GM program and channel (`smf.cpp:438-450`, `:706`) | melody-line choice (Lead role), groove (Bass role), voice-leading chordal roles |
| Planned tensions metadata (`analysis.tensions`) | not written | absent | harmony.ext and song chord-tone rules |

Consequences, stated as mechanisms only:
- After SMF re-import, chord-map, motif and planned-energy metrics have no input of record. MG-818 treats the first
  crossing from plan to SMF as a described format loss, not a null violation (`specs/818-.../spec.md:42-46`, `:104-107`).
- The melody line depends on track roles (MG-617: Lead tracks first). Roles after import come from program numbers.
  So melody-line metrics can read a different line after a round trip.
- E59 scores every arm after an SMF round trip, so metrics that read declared structure cannot separate arms by
  representation (`docs/lab/round6/experiments-r6.md`, E59 design).
- The pinned analyzer read only the first lead track, and theme recurrence was unknown for MGL songs because themes
  are not tagged (`manuscript.md:295-296`).

## 4. Declared invariances (E41 relation table)

MG-712 declares one expectation per metric and relation: transpose, tempo scale, whole-bar shift, sub-beat shift,
track reorder, channel remap, enharmonic respelling, section reorder and velocity x0.82
(`src/analysis/metric_relations_data.cpp:1-11`, reasons `:45-127`, table `:146-290`). Doubtful cells are `undeclared`.

Patterns worth knowing:
- **Every metric** is declared invariant to channel remap and enharmonic respelling (reasons `chan`, `resp`).
- **Transposition.** Interval and pitch-histogram metrics are invariant by formula (`relpitch`, `pchist`). Key- and
  chord-relative metrics are invariant only if the key, key changes and chord map move with the notes (`keyrel`,
  `:49`). This assumption fails when the key is estimated from notes or when the chord map is absent. Octave-band
  metrics are `undeclared` (`octband_t`, `:55`). Audio metrics are `undeclared` or a known change (`:56-57`).
- **Tempo scale.** All symbolic metrics read ticks, so they are declared invariant. Exceptions: groove.timing_deviation
  scales by 1/f, and expressive.tempo_deviation is near-invariant (tolerance 1e-4).
- **Sub-beat shift.** Every grid, bar-window, phase and section-count metric is `undeclared` (`t_grid` and others,
  `:88-97`). So most rhythm, groove, form and section metrics have no declared sub-beat behaviour.
- **Section reorder.** Pooled metrics are invariant. Sequence metrics (melody, interval, development, seam) are
  `undeclared` (`x_seq`, `:109`).
- **Velocity x0.82.** Most metrics read no velocity. rhythm.accent_alignment is declared near-invariant with tolerance
  0.05 (`mg287_vel_acc`, `:121`), although its formula, (on-beat minus off-beat mean velocity) / 64, scales with
  velocity. X6 found 13 of 24 pieces moved more than 0.05 (`docs/lab/paper/experiments.md:115`, `:122-126`).

These are declarations. E41 checks them (section 6). Until E41 reports, no relation is shown to hold on the
registered songs, except the MG-287 and X6 tempo, velocity and transposition checks for the eight studied metrics.

## 5. Families and metrics

Each family block lists: construct claimed, inputs, sensitivity evidence, invariances, specificity and confounds,
unknowns, and the no-aesthetic-inference line. Where a metric has its own evidence, it gets its own lines.

### 5.1 baseline.harmony (7 metrics; `metric_registry.cpp:91-111`)

- **Constructs claimed:** note time in the declared scale (scale_alignment); on-beat chord-tone share
  (chord_tone_ratio); share of dissonant simultaneous pairs (dissonance_rate); sections ending on a tonic-rooted chord
  (cadence_strength); uniform chord durations (harmonic_rhythm_regularity); small voice movement in chordal roles
  (voice_leading_smoothness); count of non-scale pitch classes (chromaticism).
- **Inputs:** notes plus the declared key; chord map for four of them; track roles for voice_leading_smoothness.
  Chord-map metrics lose their input after SMF re-import. Key-relative metrics depend on the exported key mode.
- **Sensitivity evidence:**
  - harmony.chord_tone_ratio: pitch shuffle lowered it in 36 of 36 MG-287 pieces (r = -1.00, p 2.9e-11;
    `validity-study.md:54`) and 24 of 24 X6 pieces (`experiments.md:111`). Card `checked` (`metric_registry.cpp:239`).
  - harmony.chord_tone_ratio was "resistant" to single-metric random mutation (mean gain +0.048;
    `validity-study.md:76`).
  - Others: none recorded.
- **Invariances:** chord_tone_ratio held tempo x1.3, velocity x0.82 and transposition +5 in X6 (`experiments.md:111`).
  Others are declared only (section 4).
- **Specificity and confounds:** chord_tone_ratio reads chords the engines placed. So it partly measures agreement of
  notes with the system's own chord map, not harmony heard (`manuscript.md:702-704`). scale_alignment and chromaticism
  are declared high-overlap. Dissonance pairs count interval classes without register or duration weight.
- **Open unknowns:** behaviour on outside material; behaviour when the key is wrong; chord-map circularity for the
  key estimate (E52 studies the key estimate, not these metrics).
- **No aesthetic inference:** a high chord-tone share or low dissonance is not more pleasant or better harmony.

### 5.2 baseline.melody (8 metrics; `metric_registry.cpp:112-134`)

- **Constructs claimed:** stepwise share, leap recovery, recurring interval 4-grams, direction changes, range, pitch
  entropy, interval entropy, related-but-not-identical two-bar phrases.
- **Inputs:** the MG-617 melody line (Lead tracks, else theme tracks, else highest mean pitch; top note per onset).
  Role inference after SMF import can change the line (section 3).
- **Sensitivity evidence (per metric):**
  - melody.stepwise_ratio, melody.motif_recurrence: shuffle lowered them in 24 of 24 X6 pieces
    (`experiments.md:112-113`). Cards `checked` (`metric_registry.cpp:242-247`).
  - melody.leap_recovery: lowered in 22 of 24 X6 pieces (`experiments.md:110`), but only 19% of 36 MG-287 pieces
    (fail; `validity-study.md:53`). Flagged **gameable** (`validity-study.md:75`). The cause of the disagreement is
    unknown (`metric_registry.cpp:237-238`).
  - melody.phrase_development: lowered in 19 of 24 X6 pieces, 5 unchanged (`experiments.md:109`); 69% of MG-287
    pieces, a narrow fail (`validity-study.md:51`). Flagged inflatable (`validity-study.md:73`).
  - melody.interval_entropy: rises under shuffle (3 of 24 lower, mean +0.078; `experiments.md:114`). That is the
    expected direction for an entropy. The plan listed it wrongly. Card `unchecked` (`metric_registry.cpp:248-249`).
  - contour_variety, range_usage, pitch_entropy: none recorded.
- **Invariances:** the five X6 metrics held tempo, velocity and transposition (`experiments.md:109-114`).
- **Specificity and confounds:** stepwise_ratio, interval_entropy, contour_variety and pitch_entropy share the same
  interval stream. A shuffle test separates ordered from random pitches. It does not show sensitivity to any musical
  quality of the order. Both studies used the system's own output; 19 of 24 X6 pieces were one preset
  (`experiments.md:127-128`).
- **Open unknowns:** why leap recovery and phrase development disagree between studies; behaviour on outside melodies.
- **No aesthetic inference:** more steps, more recurrence or more "development" does not make a better melody.

### 5.3 baseline.rhythm (6 metrics; `metric_registry.cpp:135-150`)

- **Constructs claimed:** weak-position onsets (syncopation), on-beat share (meter_coherence), IOI diversity, even
  onset counts per bar, similar consecutive bar patterns, beats louder than off-beats (accent_alignment).
- **Inputs:** note onsets of all tracks, drums included; velocity for accent_alignment; meter map.
- **Sensitivity evidence:**
  - rhythm.accent_alignment: unchanged under pitch shuffle, as a rhythm metric should be (`experiments.md:115`).
    Flagged **gameable** in MG-287 (`validity-study.md:77`).
  - Others: none recorded.
- **Invariances:** accent_alignment passed velocity x0.82 in MG-287 (max change 0.046; `validity-study.md:35-36`) but
  failed it in X6 (11 of 24 within 0.05; `experiments.md:115`, `:122-126`). Card `unchecked`
  (`metric_registry.cpp:250-251`). Sub-beat shifts are `undeclared` for the grid metrics.
- **Specificity and confounds:** syncopation and meter_coherence are declared high-overlap. Drums enter every count, so
  a busy drum part dominates the song value.
- **Open unknowns:** whether the declared 0.05 velocity tolerance for accent_alignment is right; swing handling.
- **No aesthetic inference:** more syncopation or tighter groove consistency is not better rhythm.

### 5.4 baseline.arrangement (6 metrics; `metric_registry.cpp:151-165`)

- **Constructs claimed:** cross-track register collisions, register separation of tracks, even note counts, declared
  tracks that play, section density contrast, mean polyphony.
- **Inputs:** notes per track and track identity; sections for section_contrast.
- **Sensitivity evidence:** none recorded.
- **Invariances:** declared only. Whole-bar shift is a known change for polyphony (`metric_relations_data.cpp:68`).
- **Specificity and confounds:** instrumentation_coverage counts tracks, so it depends on how parts are split into
  tracks. SMF import splits by (source track, channel).
- **Open unknowns:** all sensitivity.
- **No aesthetic inference:** more separation or contrast is not a better arrangement.

### 5.5 baseline.longform (7 metrics; `metric_registry.cpp:166-182`)

- **Constructs claimed:** density follows planned energy (energy_arc_fit), main theme in more sections
  (theme_recurrence), ends on a tonic-rooted chord (final_resolution), repeated one-bar track patterns
  (repetition_balance), small density jumps, sections releasing chord tension, no dominant section length.
- **Inputs:** sections and planned energy; motif tags; chord map; per-track bar patterns. Planned energy, motif tags
  and the chord map are lost in SMF (section 3).
- **Sensitivity evidence:**
  - longform.final_resolution (MG-287 O2): unchanged under shuffle, as expected (`validity-study.md:49`); resistant to
    mutation only because no operator changes the chord map (`validity-study.md:71`, `:79-80`).
  - longform.energy_arc_fit (O3): unknown on all 36 MG-287 pieces, so it could not be assessed
    (`validity-study.md:36-37`, `:50`).
  - longform.theme_recurrence: unknown for MGL songs because themes are not tagged (`manuscript.md:296`).
- **Invariances:** final_resolution held tempo and velocity in MG-287 (`validity-study.md:35`). Others declared only.
- **Specificity and confounds:** energy_arc_fit and dynamic_arc_fit compare against the system's own plan, so they
  measure plan conformance, not energy heard. final_resolution is a single binary event per song.
- **Open unknowns:** energy_arc_fit has no recorded known value on the MG-287 material; theme_recurrence has no value
  on MGL songs.
- **No aesthetic inference:** following the plan or ending on the tonic does not make a better form.

### 5.6 baseline.expression (5 metrics; `metric_registry.cpp:183-193`)

- **Constructs claimed:** velocity spread, phrase-level velocity shaping, off-grid onsets, varied gate ratio, section
  velocity following planned energy.
- **Inputs:** velocities and onsets of pitched notes; planned energy for dynamic_arc_fit.
- **Sensitivity evidence:** none recorded.
- **Invariances:** velocity_range is a known change under velocity scaling (`v_range`). velocity_arc uses a fixed
  four-bar phase, so shifts that are not multiples of 4 bars are `undeclared`.
- **Specificity and confounds:** microtiming counts any off-grid onset, including triplets and swing as written.
- **Open unknowns:** all sensitivity.
- **No aesthetic inference:** wider dynamics or more microtiming is not a more expressive performance.

### 5.7 pitch (6 metrics; `metric_pitch.cpp:95-112`)

- **Constructs claimed:** register span, duration-weighted pitch-class entropy, pitch-class transition entropy,
  distinct pitches, immediate pitch repetition, register change between sections (JSD of octave bands).
- **Inputs:** all pitched notes; sections for register_shift_jsd.
- **Sensitivity evidence:** none recorded.
- **Invariances:** transposition invariant by formula except register_shift_jsd (`octband_t`, undeclared).
- **Specificity and confounds:** range_semitones and unique_count overlap; entropy rises with random pitches, so the
  direction of change under degradation must be declared per test (the X6 interval-entropy error).
- **Open unknowns:** all sensitivity.
- **No aesthetic inference:** more pitch variety is neither richer nor worse music.

### 5.8 interval (6 metrics; `metric_interval.cpp:138-158`)

- **Constructs claimed:** mean interval size, leap share, contour reversals, longest repeated figure, gap fill after
  leaps, interval transition entropy.
- **Inputs:** the MG-617 melody line.
- **Sensitivity evidence:**
  - interval.gap_fill (MG-287 O5): rose under pitch shuffle (33% lower, r +0.67; fail; `validity-study.md:52`).
    Flagged inflatable (`validity-study.md:74`). Not measurable through the pinned CLI in X6 (`experiments.md:116`).
    Card `unchecked` (`metric_registry.cpp:252-253`).
  - Others: none recorded.
- **Invariances:** gap_fill held tempo and velocity in MG-287. Others declared only.
- **Specificity and confounds:** random pitch orders produce more filled leaps than the constructed pieces
  (`validity-study.md:57-58`). So gap_fill and leap_recovery do not separate ordered from random material.
  contour_reversal_rate is high-overlap with melody.contour_variety.
- **Open unknowns:** a construct for gap fill that random material does not satisfy.
- **No aesthetic inference:** filled gaps are a style convention, not a quality.

### 5.9 harmony.ext (6 metrics; `metric_harmonic.cpp:99-122`)

- **Constructs claimed:** chord-tone sounding time, step resolution of accented non-chord tones, chord change rate,
  common-tone retention, root-motion entropy, four-bar phrase-end cadence formulas (cadence_coverage).
- **Inputs:** chord map for all six; key; planned tensions metadata. All lose their input after SMF re-import.
- **Sensitivity evidence:**
  - harmony.cadence_coverage (MG-287 O1): unchanged under shuffle, as expected (`validity-study.md:48`); resistant
    to note mutation because it reads only the chord map (`validity-study.md:70`); unstable rank in MG-286 arms
    (`validity-study.md:90`, `:113-119`).
  - Others: none recorded.
- **Invariances:** cadence_coverage held tempo and velocity in MG-287. Others declared only.
- **Specificity and confounds:** change_rate, common_tone_retention, progression_entropy and cadence_coverage read
  only the chord map, not the notes. They describe the plan, not the realised notes.
- **Open unknowns:** behaviour when notes and chord map disagree.
- **No aesthetic inference:** more cadences or more varied root motion is not better harmony.

### 5.10 voice (6 metrics; `metric_voice.cpp:152-177`)

- **Constructs claimed:** pitch-class displacement between sonorities, outer-voice contrary motion, part crossings,
  wide upper spacing, unresolved tendency tones, parallel perfect intervals.
- **Inputs:** the sonority stream over all non-drum tracks; key and chord map for unresolved_tendency.
- **Sensitivity evidence:** none recorded.
- **Invariances:** declared invariant to transposition; crossing_rate and spacing depend on simultaneity, so section
  reorder is `undeclared`.
- **Specificity and confounds:** voices are paired by register rank across all tracks, not by real parts. So a pad
  and a bass can form a "parallel fifth". Rules come from common-practice part writing and may not apply to the genres
  the engines produce.
- **Open unknowns:** all sensitivity; style fit of the rules.
- **No aesthetic inference:** fewer parallels or crossings is a rule count, not better voice leading.

### 5.11 tension (5 metrics; `metric_tension.cpp:109-127`)

- **Constructs claimed:** a tonal tension proxy from circle-of-fifths windows (dispersion, centroid motion, key
  distance), its correlation with planned section tension, and resolution lag.
- **Inputs:** bar windows of pitch classes; key map; planned section tension (lost in SMF, default 0.5).
- **Sensitivity evidence:** none recorded. The family source states "no perception claim" (`metric_registry.cpp:207`).
- **Invariances:** transposition invariant if the key moves with the notes (`fifths`).
- **Specificity and confounds:** a proxy built from model concepts, not from a validated tension model.
  curve_correlation is undefined when planned tension is flat.
- **Open unknowns:** all sensitivity; agreement with any published tension model.
- **No aesthetic inference:** a tension curve that follows the plan is not better drama.

### 5.12 rhythm.ext (6 metrics; `metric_rhythm.cpp:180-196`)

- **Constructs claimed:** onset-position entropy, median IOI, duration entropy, Longuet-Higgins and Lee syncopation,
  bar pattern similarity, velocity agreement with metric weight.
- **Inputs:** onsets and durations on the sixteenth grid; velocity for metric_accent_alignment.
- **Sensitivity evidence:** none recorded.
- **Invariances:** grid metrics are `undeclared` for sub-beat shifts.
- **Specificity and confounds:** shares input with baseline rhythm metrics.
- **Open unknowns:** all sensitivity.
- **No aesthetic inference:** none of these says a rhythm grooves or feels good (family sources:
  `metric_registry.cpp:208-209`).

### 5.13 groove (5 metrics; `metric_groove.cpp:51-70`)

- **Constructs claimed:** kick-bass onset coincidence, complementary part coverage, accent agreement between parts,
  onset collisions, timing deviation of near-coincident onsets.
- **Inputs:** drum notes by GM pitch 35/36 and drum role or channel 10; Bass-role tracks; all parts.
- **Sensitivity evidence:** none recorded.
- **Invariances:** timing_deviation is equivariant to tempo (x 1/f). Track reorder is `undeclared` for it.
- **Specificity and confounds:** kick_bass_alignment depends on GM drum mapping and on the Bass role, which SMF import
  infers from program numbers. The family source says "no groove or pleasure claim" (`metric_registry.cpp:209`).
- **Open unknowns:** all sensitivity; behaviour with non-GM drum maps.
- **No aesthetic inference:** aligned kick and bass is a description, not groove quality.

### 5.14 texture (7 metrics; `metric_texture.cpp:93-115`)

- **Constructs claimed:** mean and variance of sounding voices, empty beats, sustained overlap, register occupancy,
  variance of active tracks, density arc.
- **Inputs:** notes of all tracks over time.
- **Sensitivity evidence:** none recorded.
- **Invariances:** whole-bar shifts change empty_beat_rate (known change); register_occupancy is `undeclared` under
  transposition.
- **Specificity and confounds:** polyphony_mean overlaps arrangement.polyphony. Same-key overlap resolution in SMF
  export changes durations and so can change overlap counts.
- **Open unknowns:** all sensitivity.
- **No aesthetic inference:** a fuller or sparser texture is not better.

### 5.15 form (6 metrics; `metric_form.cpp:113-133`)

- **Constructs claimed:** bar self-similarity, repeated block coverage, section contrast, recurring bars, novelty at
  section boundaries, phrase length entropy.
- **Inputs:** a bar similarity matrix of pitched notes; sections; the phrase rule uses "Lead track, else highest mean
  pitch", which differs from the MG-617 line.
- **Sensitivity evidence:** none recorded. The family adapts audio-structure methods to symbols
  (`metric_registry.cpp:211`).
- **Invariances:** whole-bar shifts and section reorder are `undeclared` (`b_form`, `x_form`).
- **Specificity and confounds:** two different melody-line rules exist in the registry. A loop song and a through-
  composed song are a key known-groups case (E43 RT-C15-2), not yet tested.
- **Open unknowns:** all sensitivity; separation of loop from form.
- **No aesthetic inference:** more repetition or more contrast is not a better form.

### 5.16 development (5 metrics; `metric_development.cpp:109-123`)

- **Constructs claimed:** edit distance of later cells from the opening motif, kinds of transformation, return timing
  of the opening motif, novel windows, a repetition-variation balance.
- **Inputs:** the melody line by the "Lead track, else highest mean pitch" rule; intervals and IOIs.
- **Sensitivity evidence:** none recorded for the metrics. E04 calibrates the separate development detector, not
  these metrics.
- **Invariances:** sub-beat shift is invariant by formula (`ioi_t`); section reorder `undeclared`.
- **Specificity and confounds:** "opening motif" is the first four intervals, a fixed choice. repetition_balance is a
  conformance metric with a built-in optimum at r = 0.5, which is a design choice, not a finding.
- **Open unknowns:** all sensitivity.
- **No aesthetic inference:** more transformation types is not better development.

### 5.17 expressive (6 metrics; `metric_expressive.cpp:53-76`)

- **Constructs claimed:** pitch-velocity correlation, bar dynamic range, articulation ratio, tempo map deviation,
  phrase-end lengthening, accent consistency.
- **Inputs:** velocities, durations, tempo map, melody phrases.
- **Sensitivity evidence:** none recorded.
- **Invariances:** tempo_deviation near-invariant (1e-4); dynamic_range a known change under velocity scaling.
- **Specificity and confounds:** tempo_deviation reads the tempo map only, so it describes the plan's tempo changes,
  not timing performed in notes.
- **Open unknowns:** all sensitivity.
- **No aesthetic inference:** these describe notation-level dynamics and timing, not a performance that sounds good.

### 5.18 audio (7 metrics; `metric_audio.cpp:93-107`)

- **Constructs claimed:** RMS and peak level, clipping, crest factor, silence, transient density, spectral centroid of
  the preview render.
- **Inputs:** the built-in preview render (int16 samples), not the user's synthesizer.
- **Sensitivity evidence:** none recorded.
- **Invariances:** mostly `undeclared`; velocity scaling is a known level change.
- **Specificity and confounds:** values depend on the preview oscillators. Units are dBFS, "not loudness" and "not
  true peak" (`metric_audio.cpp:93-95`).
- **Open unknowns:** transfer to any other renderer.
- **No aesthetic inference:** level and spectrum of a preview render say nothing about mix or timbre quality.

### 5.19 song (8 metrics; `metric_song.cpp:266-319`)

- **Constructs claimed:** chorus hook return and distinctiveness; melody chord-tone time, strong-beat chord tones,
  in-scale time, weakest section fit (four guards); section contrast; measured energy following planned energy (guard).
- **Inputs:** section types (chorus by name), the MG-617 melody tracks, chord map, planned tensions, planned energy.
  Section type after SMF import comes from the marker label (`smf.cpp:615-622`). Chord map and planned energy are lost.
- **Sensitivity evidence:** none recorded in the registry. The family came from a lab prototype
  (`metric_registry.cpp:214`).
- **Invariances:** declared invariant to transposition and tempo; section reorder `undeclared` for the hook metrics.
- **Specificity and confounds:** the guards warn on low values; a value inside the band is not a pass of quality. The
  hook metrics need a section named "chorus", so they measure the plan's labels as well as the notes.
- **Open unknowns:** all sensitivity; behaviour on songs without chorus labels.
- **No aesthetic inference:** a recurring hook is not a good hook.

### 5.20 seam (6 metrics; `metric_seam.cpp:351-365`)

- **Constructs claimed:** melodic leap across section boundaries, onset density step, pitch-class continuity,
  authentic or half cadence at section ends (realised notes), long closing note, tonic closing note.
- **Inputs:** section start ticks; melody notes; the notes-only key (MG-736), so the key estimate replaces the declared
  key. Section starts survive SMF as markers.
- **Sensitivity evidence:** fixtures only (`tests/r6/seams/seam_metrics_check.cpp`, per `metric_seam.cpp:346`).
  closing_long_note and closing_tonic are `by_construction` for the MG-760 arm (`metric_seam.cpp:361-364`).
- **Invariances:** section reorder `undeclared` (boundaries meet different material).
- **Specificity and confounds:** the cadence metric depends on the key estimator and the cadence checker; their own
  accuracy is measured elsewhere (E51, E52). Two of six seam metrics are satisfied by how one arm is built.
- **Open unknowns:** sensitivity on varied material; boundary rules on songs with few sections.
- **No aesthetic inference:** a closed cadence at a boundary is not a better transition.

## 6. Which registered entries will give metric-validity evidence

Run plan source: `docs/lab/round7/run-readiness-matrix-2026-12-08.md:62-68`, `:85`. All runs in this window are
exploratory; "No result of these runs is confirmatory" (`docs/lab/round7/baseline-readiness-note.md:9`). This table
lists what each entry is designed to report. It does not predict outcomes.

| Entry | Weight | What it reports about metrics | In the current exploratory window |
|---|---|---|---|
| E07 | check | which note, tempo and meter fields survive SMF export and re-import | yes (independent offline entry) |
| E09 | check | per-metric seed SD and ICC; composite ICC | yes |
| E10 | contrast (C13-R3) | whether optimising the composite raises it while adherence falls | yes |
| E17 | contrast (C17-R3) | seam cadence rate for boundary-aware engines vs current | yes |
| E41 | check | each metric against its declared relations; negative control | yes, in a quiet window (`run-readiness-matrix:82-83`) |
| E43 | contrast (C13-R1) | known-groups and graded sensitivity per construct | **no**: not_run / holdout_sealed (`run-readiness-matrix:85`; `baseline-readiness-note.md:126`) |
| E44 | census | effective number of metrics, redundancy clusters | yes |
| E59 | contrast (C13-R1) | composite and headline metrics vs constant, arpeggio and random controls after one SMF import path | yes |
| E64 | check | null control (project and SMF round trips) and graded perturbations on 24 songs | yes |

Notes:
- E43's stratum M (24 main songs) is also inside the not-run entry, so per-metric graded verdicts will not exist from
  this window.
- MG-807 metric cards wait for E41, E43 and E44 (`run-readiness-matrix:66`). With E43 not run, card updates from this
  window can cover relations and redundancy, not construct sensitivity.
- E64 counts a known-to-unknown change as a move, but treats the first plan-to-SMF crossing as described format loss
  (`specs/818-.../spec.md:42-46`, `:103-107`, FR-003). Readers should keep the two lists apart.
- E04, E51 and E52 measure detectors, checkers and the key estimate that some metrics use. They do not test metrics.

## 7. Gaps worth a future study

1. **Construct sensitivity is untested for about 116 of 124 metrics.** Only eight metrics have any known-groups or
   invariance evidence (MG-287, X6). E43 is held, so no graded per-metric verdicts will exist after this window.
2. **No outside reference material.** Every metric check so far used the system's own output (`manuscript.md:702-704`).
   A study on independently written or public-domain material is needed before any metric is read as tracking a
   construct beyond the engines.
3. **Format dependence.** Chord-map, motif, planned-energy and role-dependent metrics lose or change their input in
   SMF. A per-metric table of values before and after SMF round trip, with role inference held fixed, would show which
   metrics can be compared across import paths.
4. **Declared-relation errors.** accent_alignment's velocity tolerance contradicts its formula and X6. Key-relative
   invariance assumes the chord map and key move with the notes. Many sub-beat and section-reorder cells are
   `undeclared`. A review of the relation table against formulas, before E41-style checks, would close this.
5. **Two melody-line rules.** Baseline, interval and song metrics use MG-617; form, development and expressive use
   "Lead track, else highest mean pitch". A study of how often the two lines differ, and how much the metrics move,
   is needed before comparing families.
   Correction 2026-12-09 (second pass, code read): the form and expressive card texts say "Lead track, else highest
   mean pitch", but their code calls the MG-617 line (`metric_form.cpp:259`, `metric_expressive.cpp:87`,
   `metric_families.h:32-34`). Only the development family has its own rule: the first Lead track, else the highest
   mean pitch (`metric_development.cpp:213-224`), where MG-617 merges all Lead tracks. So the two-rule gap is
   development vs the rest, plus card text that does not match the code for form and expressive. Sections 5.15-5.17
   are read with this correction.
6. **Gaming under strong optimisation.** MG-287 used a weak random-mutation search. Leap recovery and accent alignment
   were already gameable. A stronger optimiser could inflate metrics marked resistant (`validity-study.md:104-105`).
7. **Confidence is not reliability.** Confidence is a count ramp. Per-metric reliability needs E09-style seed variance
   and test-retest data across briefs, reported per metric.
8. **Listener agreement.** No metric has listener evidence. Any future link to perception needs a separate,
   consented study; until then every metric stays diagnostic.

## 8. Per-metric register (second pass, 2026-12-09)

This section closes the open part of REV-12 (`rev18-reconciliation.md:60`; `docs/lab/research-review.md:443`). For
each metric that the manuscript, an RC1 primary or a CS-1 endpoint names, it states: what it measures, its unit, its
invariance to transposition, tempo and instrument, its blind spots and unknowns, what MIDI export loses, and its use.
No result of the RC1 runs was read. Cells that need RC1 outputs say **post-run**.

**Use rule (all rows).** Metrics are guards, not quality judgements. Every registry card reads "diagnostic, not
quality" (`include/midigenesis/analysis/metric_registry.h:39`). The registry kind is descriptor, conformance or guard
(`metric_registry.h:25-29`). In this paper all three are read as guards or descriptions. No row is a quality claim.

### 8.1 Legend

- **T (transposition) and Tempo.** The MG-712 declaration (`src/analysis/metric_relations_data.cpp:45-64`, table
  `:149-286`). These are declarations, not results, until E41 reports (post-run). `inv` = declared invariant
  (tolerance 1e-9 unless stated). `inv-k` = invariant only if the key, key changes and chord map move with the notes
  (`:49`). `undecl` = no claim. `chg` = known change. `eq(x1/f)` = equivariant. X6 or MG-287 test results are added
  where they exist.
- **Instr (instrument).** MG-712 has no instrument or program relation (relation keys,
  `metric_relations_data.cpp:138-140`). So no metric has a declared instrument invariance. The code says what the formula reads:
  - `I0`: reads no GM program. It uses the role only to drop drums (role Drums or Percussion, or channel 10). A program
    change leaves it unchanged, unless a track moves to or from channel 10.
  - `IR`: also reads a named role (Lead, Bass or chordal roles), mostly through the MG-617 melody line
    (`src/analysis/metric_families.h:32-34`). In memory the role comes from the plan. After SMF import it comes from the
    GM program (`src/midi/smf.cpp:438-450`), so a program change can change the value of an imported song.
  - `IA`: reads the preview render, which includes instrument timbre (`src/analysis/metric_audio.cpp:1-5`).
  - `IP`: reads the GM program by design (a CS-1 scope check).
- **MIDI export** (section 3 table; `src/midi/smf.cpp:346-436`, `:615-622`):
  - `X0`: pitch, onset and duration are kept. Same-pitch overlaps on one track are rewritten, so durations change and
    a re-import can drop notes (manuscript section 5.5). Velocity is clamped to 1..127.
  - `XK`: reads the declared key. A non-major/minor mode is approximated by the key signature (`smf.cpp:365-373`).
  - `XC`: reads the chord map or planned tensions. Not written; after re-import the metric is unknown.
  - `XM`: reads motif tags. Not written; unknown after re-import.
  - `XE`: reads planned section energy or tension. Not written; re-import sets 0.5, so the metric returns a known
    value, not unknown (rev12-construct-checks.md 3.12).
  - `XS`: reads sections. Kept as markers; the type is the label without trailing digits.
  - `XR`: reads roles; see `IR`.
  - `XT`: reads the tempo map. Kept.
  - `XA`: computed from a render of the in-memory song. The SMF is not involved. A render after re-import inherits
    the `X0` and `XR` changes; that path is not tested.

### 8.2 Detailed rows: the 21 registry metrics named by the manuscript or an RC1 primary

Sources for each row: the registry formula (`docs/metrics/metric-registry.json`), the relation table, sections 3-5
above and rev12-construct-checks.md (cited by case). Common post-run cells for every row: E09 seed SD and ICC, E41
relation verdicts, E44 redundancy cluster, E64 null-control move. E43 (per-metric graded sensitivity) is not run
(holdout_sealed), so construct sensitivity stays open for every row.

**harmony.chord_tone_ratio** (conformance). Named by: X6, X7 objective, C_F (E09, E11), C_W (E10, E59).
- Measures: share of on-beat pitched notes inside a chord-map span whose pitch class is in that chord
  (`src/analysis/analysis.cpp:250-261`).
- Unit: ratio 0..1.
- Invariance: T `inv-k`; held for +5 in X6. Tempo `inv`; held for x1.3 in X6. Instr `I0`. Velocity held in X6.
- Blind spots: reads the engine's own chord map, so it measures agreement of notes with the plan, not harmony heard
  (construct checks CT1-map). Off-beat notes never count. A 1-tick shift of every note makes it unknown. Sub-beat
  shifts are `undecl`.
- MIDI export: `XC`; unknown after re-import (CT1-smf).

**melody.leap_recovery** (conformance). Named by: X6, C_F; classical profile in C_W.
- Measures: share of melody-line leaps (|interval| > 4) followed by a contrary step (|interval| <= 2); 1.0 with
  confidence 0.3 when there is no leap (`analysis.cpp:322-333`).
- Unit: ratio 0..1.
- Invariance: T `inv`, Tempo `inv`; both held in X6 and MG-287. Instr `IR`.
- Blind spots: a line with no leaps scores the maximum. Gameable under weak mutation
  (`docs/lab/engineering/metrics-studies/validity-study.md:75`). Shuffle lowered it in 22 of 24 X6 pieces but only
  19% of MG-287 pieces; the cause is unknown.
- MIDI export: `X0 XR`; the melody line can change after import.

**interval.gap_fill** (conformance). Named by: X6 ("missing", not reported by the pinned CLI), C_F.
- Measures: share of leaps (|interval| >= 5) whose next three intervals give net contrary motion of at least half
  the leap (`src/analysis/metric_interval.cpp:202-218`).
- Unit: share of leaps.
- Invariance: T `inv`; Tempo `inv` (held in MG-287). Instr `IR`.
- Blind spots: the sum is net motion, not contrary moves only. Random orders fill more leaps than ordered lines
  (MG-287 r +0.67; construct checks GF-perm 1.0 vs GF-ord 0.0). Unknown with no leap, and C_F then averages the rest.
- MIDI export: `X0 XR`.

**rhythm.accent_alignment** (conformance). Named by: X6, C_F; rock profile in C_W.
- Measures: 0.5 + (mean on-beat velocity - mean off-beat velocity) / 64, clamped to 0..1, over every note of every
  track, drums included (`analysis.cpp:384-409`).
- Unit: ratio 0..1.
- Invariance: T `inv` (reads no pitch). Tempo `inv`. Velocity x0.82 is declared near-invariant (tolerance 0.05),
  which the formula contradicts for an on/off gap above 17.8 steps; X6 found 11 of 24 within (construct checks 3.5).
  Instr `I0`, but drum velocities enter the value.
- Blind spots: a loud kick makes a flat melody "accented" (A2). In 6/8 an eighth grid has no off-beat, so the value
  is 0.5 (A4). Clamping hides changes for large gaps.
- MIDI export: `X0`; velocities clamped to 1..127.

**melody.stepwise_ratio** (descriptor). Named by: X6, C_W.
- Measures: steps (1-2 semitones) / non-zero melody-line intervals; 0.0 when every interval is 0.
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`; held in X6. Instr `IR`.
- Blind spots: a repeated note gives 0.0, not unknown. The X6 shuffle test separates ordered from random pitches; it
  shows nothing about a musical quality of the order.
- MIDI export: `X0 XR`.

**melody.motif_recurrence** (descriptor). Named by: X6, X7 objective, C_W.
- Measures: share of interval 4-gram occurrences whose 4-gram occurs more than once (`analysis.cpp:334-337`).
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`; held in X6. Instr `IR`.
- Blind spots: rhythm-blind and exact. A repeated note or loop gives 1.0, above a clearly transposed motif (0.3333;
  construct checks MR-b, MR-d). One changed interval breaks a match.
- MIDI export: `X0 XR`.

**melody.interval_entropy** (descriptor). Named by: X6 (misassigned).
- Measures: H(counts of min(12, |interval|)) / log2(13) over melody-line intervals.
- Unit: ratio 0..1 (normalised bits).
- Invariance: T and Tempo `inv`; held in X6. Instr `IR`.
- Blind spots: it rises under shuffle, as an entropy should; the X6 plan listed the wrong direction. No direction
  means "better".
- MIDI export: `X0 XR`.

**melody.phrase_development** (conformance). Named by: X6; classical profile in C_W.
- Measures: share of consecutive two-bar segment pairs whose positional interval similarity lies in [0.25, 0.95).
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`; held in X6 and MG-287. Sub-beat shift `undecl`. Instr `IR`.
- Blind spots: the band is a fixed design choice. 19 of 24 X6 pieces moved; 69% of MG-287 pieces (a narrow fail).
  Flagged inflatable (`validity-study.md:73`).
- MIDI export: `X0 XR`.

**harmony.scale_alignment** (conformance). Named by: C_W (E10, E59).
- Measures: share of pitched note time inside the scale of the declared key (fallback major). Key changes are not
  read (construct checks 3.9).
- Unit: ratio 0..1.
- Invariance: T `inv-k`. Tempo `inv`. Instr `I0`.
- Blind spots: it reads the declared key, not the notes (SA-1 0.80 vs SA-1G 1.0 on the same notes). It cannot tell a
  song from its brief's key error.
- MIDI export: `XK`; a modal key can change scale after a round trip (SA-3).

**harmony.cadence_strength** (conformance). Named by: C_W.
- Measures: share of sections whose chord-map chord at the section's last tick has the key tonic as root.
- Unit: ratio 0..1.
- Invariance: T `inv-k`. Tempo `inv`. Instr `I0`.
- Blind spots: reads the chord map only, never the notes (CS-3). Mode-blind: C minor counts in C major.
- MIDI export: `XC XK XS`; unknown after re-import.

**rhythm.meter_coherence** (descriptor). Named by: C_W.
- Measures: share of notes (all tracks) with tick-in-bar a multiple of the bar-0 beat (`analysis.cpp:369-381`).
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`. Sub-beat shift `undecl` (a shift can drive it to 0, MC-3). Instr `I0`, drums
  included.
- Blind spots: in 6/8 any eighth grid gives 1.0 (MC-2), so values are not comparable across metres. The beat comes
  from bar 0 only.
- MIDI export: `X0`.

**rhythm.groove_consistency** (descriptor). Named by: C_W extra in progressive_trance, the default profile for an
imported SMF (rev12-construct-checks.md 1); X7 objective.
- Measures: mean Jaccard similarity of the sixteenth-grid onset sets of consecutive bars.
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`. A whole-bar shift is a known change (`b_groove`). Sub-beat shift `undecl`. Instr `I0`,
  drums included.
- Blind spots: a loop scores 1.0. Pitch-blind. How onsets off the sixteenth grid (triplets) are placed is not stated
  in the card: unknown.
- MIDI export: `X0`.

**arrangement.role_separation** (conformance). Named by: C_W, X7 objective.
- Measures: mean pairwise |difference| of the tracks' median pitches, / 24, clamped; 1.0 with confidence 0.2 for one
  track (`analysis.cpp:430-434`).
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`. Instr `I0`: despite the name it reads track identity, not role.
- Blind spots: a single track and a two-octave spread both saturate at 1.0 (RS-1, RS-3, RS-5). It depends on how
  parts are split into tracks.
- MIDI export: `X0`; SMF import splits tracks by (source track, channel), which can change the track set.

**arrangement.register_collisions** (descriptor). Named by: X7 objective (negated).
- Measures: share of pitched notes that overlap in time a note of another pitched track within 2 semitones
  (`analysis.cpp:415-429`).
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`. Instr `I0`.
- Blind spots: no timbre or masking; tuning of pitched drums and spectral masking are outside it
  (`docs/lab/paper/technical-report.md` section 6.7). Deliberate doublings count as collisions. Depends on track split.
- MIDI export: `X0`; overlap durations can change.

**arrangement.section_contrast** (descriptor). Named by: C_W extra in progressive_trance (and other profiles).
- Measures: min(1, coefficient of variation of notes starting per bar in each section).
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`. Sub-beat shift `undecl` (`t_secnote`). Instr `I0`, drums included.
- Blind spots: density only. Needs two sections.
- MIDI export: `XS`; with no markers there are no sections, and it is unknown.

**longform.energy_arc_fit** (conformance). Named by: manuscript (the MG-287 "energy-arc objective", unknown on every
piece), C_W at weight 2.
- Measures: (Pearson r of planned section energy with onsets per bar per section + 1) / 2; needs three sections
  (`analysis.cpp:447-460`).
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`. Instr `I0`, drums count as density.
- Blind spots: plan conformance, not energy heard. A flat plan returns a known 0.5, not unknown (EA-2).
- MIDI export: `XE XS`; after re-import every section has energy 0.5, so the value is a known 0.5 (EA-4).

**longform.theme_recurrence** (conformance). Named by: manuscript section 3.7, C_W.
- Measures: the largest share of sections that contain a note tagged with one recorded motif.
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`. Instr `I0`.
- Blind spots: reads motif tags, not notes. Unknown for MGL songs, whose themes are not tagged (manuscript 3.7).
- MIDI export: `XM`; unknown after re-import.

**longform.final_resolution** (conformance). Named by: C_W.
- Measures: 1 if the root of the last chord-map event is the key tonic, else 0.
- Unit: binary 0 or 1.
- Invariance: T `inv-k`. Tempo `inv` (held in MG-287). Instr `I0`.
- Blind spots: one event per song. Chord map only, mode-blind. The last chord may lie after the last note (CS-4).
- MIDI export: `XC XK`; unknown after re-import.

**expression.velocity_range** (descriptor). Named by: C_W.
- Measures: (95th minus 5th percentile of pitched velocities) / 127.
- Unit: ratio 0..1.
- Invariance: T and Tempo `inv`. Velocity x0.82 is a known change (falls). Instr `I0`.
- Blind spots: one accent moves it from 0 to 0.37 (construct checks 3.16). It reads notated velocity, not loudness.
- MIDI export: `X0`; velocity clamped.

**seam.cadence_at_boundary** (descriptor). Named by: E17 primary; E29 secondary.
- Measures: per interior section boundary, 1 when the realised-notes checker finds an authentic or half cadence at
  the end of the section, 0 for plagal, deceptive or none, unknown when not applicable. The key is the song-level
  notes-only key (`src/analysis/metric_seam.cpp:101-160`).
- Unit: share of boundaries.
- Invariance: T `inv-k`; the key is estimated from the notes, so it moves with them. Tempo `inv`. Instr `I0` for the
  pitched-track filter; how the chord labeller weighs voices or roles was not read here (open).
- Blind spots: a half cadence counts as much as a full close. One key per song, so a local cadence in another key
  reads as none (SC-MOD). It depends on the key estimate (E52) and the checker (E51). Not-applicable boundaries shrink
  the denominator.
- MIDI export: `XS`; it reads notes, not the chord map, so it survives export if markers are written.

**song.melody_chord_tone_time** (guard). Named by: shares its rule with the E29 chord-fit check
(`src/analysis/metric_song.cpp:222-240`; `src/orchestration/autonomy_loop.cpp:261`).
- Measures: share of melody note time whose pitch class is a tone of the chord sounding at the onset; planned
  tensions count as chord tones.
- Unit: share of melody note time, 0..1.
- Invariance: T `inv-k`. Tempo `inv`. Instr `IR`.
- Blind spots: circular with the engine's chord map (CF-1 = CF-3). A note crossing a chord change is judged by its
  onset chord only (CF-2). The E29 pass line 0.5 is uncalibrated (`include/midigenesis/analysis/brief_adherence.h:66`).
- MIDI export: `XC XR`; unknown after re-import.

### 8.3 Measures outside the registry (16)

**M1. C_F, the fitness composite** (E09, E11). Use: ranking aid, read as a guard.
- Measures: equal-weight mean of the known values of melody.leap_recovery, interval.gap_fill,
  harmony.chord_tone_ratio and rhythm.accent_alignment (`src/analysis/ranking.cpp:120-139`;
  rev12-construct-checks.md 1).
- Unit: dimensionless 0..1.
- Invariance: T `inv` or `inv-k` through its members; Tempo `inv`; Instr `IR` through leap_recovery and gap_fill.
- Blind spots: a repeated note scores 0.8333 and a varied melody 0.5625 on constructed input (construct checks 3.3).
  Unknown members drop out, so the mean averages different sets per song. Three members are gameable or failed.
- MIDI export: chord_tone_ratio goes unknown, so the mean is over three metrics after re-import.
- Post-run: E09 ICC(1).

**M2. C_W, the weight-profile composite** ("the composite" of manuscript 3.7 and X7; E10, E59; `campaign`). Use: guard
score. The code calls it "not a measure of musical quality" (`src/evolution/staged_campaign.cpp:308`).
- Measures: sum(weight x value) / sum(weights of known metrics), with coverage = known weight / total weight
  (`src/analysis/analysis.cpp:734-750`; weights `:636-671`).
- Unit: dimensionless 0..1, plus coverage 0..1.
- Invariance: as its members (8.2). Instr `IR` through stepwise_ratio and motif_recurrence.
- Blind spots: the profiles are hand-written and not fitted to listeners (manuscript 3.7). Loops score high (W-chord
  0.80, W-arp 0.75). Flat planned energy enters as a known 0.5. The progressive_trance syncopation target is never
  used (construct checks 3.4).
- MIDI export: on the SMF route 8 of 18 weight units go unknown and the rest renormalise. Native and imported scores
  are different quantities.
- Post-run: E59 AUC against trivial generators; E10 exploit share.

**M3. Realised key, notes only** (Krumhansl-Kessler; E10, E11, E17, E29, E52, E56, E57, E63; product side of the CS-1
key scope check). Use: input to adherence checks.
- Measures: the major or minor key whose rotated profile has the highest Pearson r with the duration-weighted
  pitch-class histogram of non-drum tracks (`src/analysis/key_estimate.cpp:79-151`).
- Unit: key label (tonic and mode); score r in -1..1.
- Invariance: T: the label moves with the notes and r is unchanged. Tempo `inv` (durations in ticks). Instr `I0`.
- Blind spots: empty or flat input returns C major, so a C major target passes with no evidence (K0, K-flat). Modal
  targets are judged by pitch-class set only. Plain diatonic material reads as major. One key per song.
- MIDI export: `X0`; reads notes only.
- Post-run: E52 accuracy on clear diatonic passages.

**M4. R6-007 adherence verdict, score vs plan** (E10, E11, E56; the field rules behind E57 and E63). Use: check.
- Measures, per field (`src/analysis/brief_adherence.cpp:697-783`): tempo = first tempo within 0.5 BPM; metre = bar 0
  exact; key = M3 against the plan key; length within 1 bar; sections = declared section count and bars; chords =
  each plan chord against the score chord map at its start.
- Unit: pass, fail or not given per field; pass rate per song or prompt.
- Invariance: the key field moves with a transposed target; tempo is not tempo-invariant by design; Instr: none read.
- Blind spots: only the first tempo and first metre are read. Sections and chords read declared structure, not the
  realised notes. The key field inherits M3's failure modes.
- MIDI export: sections come from markers; the chord field has no verdict after re-import ("no chord map").

**M5. Stated-attribute adherence on declared metadata** (X2; X8 measure 5). Use: check.
- Measures: key from the declared key, tempo from the first tempo (X8: within 1 BPM of the hint), metre where written;
  X2 also duration within 10%; genre preset post hoc (manuscript 5.2, 5.8; `docs/lab/paper/experiments.md:303-321`).
- Unit: share of briefs or prompts.
- Blind spots: declared metadata, not attributes realised in the notes (manuscript 8.1, construct validity). X2 hit a
  ceiling partly by design.
- MIDI export: not involved.

**M6-M10. Parameter-control measures** (X3; E03). Use: manipulation check.
- M6 notes per bar (X3) and M7 mean velocity (X3). E03 (`tools/evidence/entries/e03.cpp:123-170`): density = note
  count; energy = mean velocity of all notes (same construct as M7); M8 velocity = mean velocity of channel-10 notes;
  M9 swing = mean off-beat fraction of onsets on the E03_SWING track; M10 tension = a per-track index of onset count,
  mean pitch and mean velocity.
- Units: notes per bar or notes; velocity steps 1..127; fraction of a beat; index (E03 FR-003).
- Invariance: all read ticks, so tempo `inv`. Velocity measures read no pitch. M10 reads mean pitch, so it is not
  transposition invariant. Instr: M8 depends on which notes are on channel 10.
- Blind spots: Spearman rho ignores magnitude (manuscript 5.3; `experiments.md:277`, `:336-338`). Velocity is
  notated, not heard. "A monotone response is not evidence that a change is musically useful" (manuscript 5.3).
- MIDI export: velocities clamped; otherwise kept.

**M11. Note round-trip preserved fraction** (X5, X8; E07 primary). Use: check.
- Measures: share of note events identical after compile, decompile and compile (X5, X8) or after SMF export and
  re-import (E07).
- Unit: share of note events.
- Blind spots: it tests note serialisation, not recovery of the plan (manuscript 5.5). All X5 losses were same-pitch
  overlaps. Such counts differ between tools (manuscript 5.5).
- MIDI export: this is the export measure itself. Post-run: E07.

**M12. Byte and hash identity** (X1, X8; E01, E26, E58). Use: check of re-execution, not of music.
- Unit: identity rate. Invariances do not apply. Blind spot: holds for one machine, binary and runtime library
  (manuscript 8.2 item 10).

**M13. E02 notes-only segmentation form adherence.** Use: check.
- Measures: share of brief section targets met by a segmentation of the realised notes (bar-level pitch-class and onset
  vectors, novelty boundaries, recurrence labels; `experiments-r6.md:115`).
- Unit: share of targets.
- Unknowns: the segmenter's invariances and accuracy are not documented here; its parameters are fixed by hand in a
  frozen script. Post-run.

**M14-M16. Detector measures**: M14 E04 motif-finder recall (R6-019); M15 E31 cross-track motif link rate minus
chance; M16 E32 near-duplicate guard recall (the manuscript mentions the E32 guard). Use: checks of detectors on planted
cases, not song metrics. Unit: recall or share. Invariances: not documented here (open). Post-run.

### 8.4 CS-1 endpoints and scope checks (10)

Sources: `rev14-new-study-protocol-draft.md` sections 4 and 10; `docs/lab/paper/candidate-studies.md:290-293`.
RC1 computes none of these. No product or oracle code exists yet (`docs/lab/paper/findings-backlog.md`, FB-002 and
FB-003: MG-1102, MG-1045). So they are not post-run for RC1; they belong to the 400 USD study. Goldens:
rev10-fidelity-and-oracles.md G01-G21 and goldens-second-pass.md.

Shared basis: a note tuple is (track id, MIDI pitch, onset tick, duration ticks, velocity) at 480 PPQ. Tracks match by
track id and GM program. Matching is exact, with no tolerance (protocol section 4). The channel is not in the tuple
(candidate-studies.md S-1 row).

**E1. P, locked-material preservation** (tested secondary H1). Use: preservation check, not quality.
- Measures: |L ∩ O| / |L| over multisets of tuples in the lock set.
- Unit: integers P_num / P_den, never reduced; 0/0 is undefined, never 1.
- Invariance: T: not invariant by design (a transposed locked note is lost). Tempo: the tempo map is not in the tuple,
  so a tempo change on locked material is not seen (blind spot). Instr: a changed program on a locked track makes all
  its notes count as lost (G12b ruling, goldens-second-pass.md:43).
- Blind spots: velocity +1 counts as a lost note (G03). Locked chords are compared apart and are product-only (S-12
  option B). Controllers, pitch bend, tempo and key signatures are not compared. Near 1 under S by construction. A
  cell with no output scores O empty.
- MIDI export: computed on the exported SMF after re-import. Same-pitch overlaps decode by a fixed pairing rule (G14).
  A division that does not scale to 480 is flagged invalid (G10b).

**E2. D_lock, lock drift.** Measures |L \ O| + |O \ L|. Unit: note edit operations. Same invariances as P. A note
inserted in a locked range counts (G07); a changed field counts 2 (delete plus insert).

**E3. R_scope.** 0 if every scope check passes, else N_scope (base notes in the scope). Unit: note edit operations.
Blind spot: a near miss costs as much as a bad scope.

**E4. E, edits needed** (primary H2 and H3). E = D_lock + R_scope; E_max = N_base + N_scope for an invalid or missing
export. Unit: note edit operations. "Not a model of a real editor's effort" (protocol 4.2). Zero-inflated. All notes
weigh the same.

**E5. Acceptable export.** E = 0: the round trip gives the same tuples, D_lock = 0, and every scope check passes.
Unit: binary.

**E6-E10. Scope checks** (closed list, protocol 4.2; checks, written with the brief, each failing on the base song).
Independent side: `mg_oracle_theory` and plain counting (protocol 10).
- E6 key and mode of the scope. Unit: key label. T-sensitive by design. Product side has M3's failure modes; the
  oracle uses a third profile method (S-4). Instr `I0`.
- E7 pitch range of a named track. Unit: MIDI note numbers (semitones). T-sensitive by design.
- E8 note density range. Unit: notes per bar. Tempo `inv`; depends on bar length, so on the metre. Which tracks count
  in a region scope is not stated in the draft (open).
- E9 GM program of a named track. Unit: program number. Instrument-specific by design (`IP`).
- E10 bar count of the scope. Unit: bars. Depends on the metre map.
- Withdrawn: chord at a named bar (protocol change log 2026-12-09f; owner S-12).

### 8.5 The 42 RC1 primaries

Classes: **M** a musical measure (rows in 8.2-8.3); **D** accuracy of a detector, checker or parser; **S** a statistic
over metrics; **P** a process or system count with no musical construct (the six REV-12 fields do not apply). Source:
the "Primary metric" line of each entry in `docs/lab/round6/experiments-r6.md` (text only). All results are post-run;
E43 is not run (holdout_sealed).

| Entry | Primary, short | Class | Register |
|---|---|---|---|
| E01 | SMF sha256 identity rate | P | M12 |
| E02 | notes-only form adherence, full minus flat | M | M13 |
| E03 | Spearman rho, set vs measured | M | M6-M10 |
| E04 | motif-finder recall | D | M14 |
| E05 | false-pass rate on invalid items | D | - |
| E06 | false-refusal rate, lock-touching proposals | P | - (scores the decision, not the notes; FB-002) |
| E07 | notes round-tripped exactly (SMF) | M | M11 |
| E08 | accepted-revision loss count | P | - |
| E09 | ICC(1) of the composite | S | M1 |
| E10 | exploit share minus random-search share | S | M2, M4 |
| E11 | R6-007 pass rate of each ranker's top pick | M | M4 (rankers: M1, M2) |
| E13 | token-cap stop share | P | - |
| E14 | documented terminal state share | P | - |
| E15 | endpoints owned by the CLI process | P | - |
| E17 | seam cadence rate, paired difference | M | 8.2 seam.cadence_at_boundary |
| E26 | content root hash identity | P | M12 |
| E29 | anytime AUC of note-level satisfaction | M | M3, 8.2 song.melody_chord_tone_time |
| E31 | cross-track motif link rate minus chance | D | M15 |
| E32 | near-duplicate guard recall | D | M16 |
| E34 | containment count | P | - |
| E35 | false-accept rate | P | - |
| E36 | violation count | P | - |
| E39 | sign agreement share | S | - |
| E41 | relation pairs that hold | S | 8.6 (all 124) |
| E42 | parser explicit-field agreement | D | - |
| E43 | mean direction-signed rho (not run) | S | 8.6 (construct metrics) |
| E44 | effective number of metrics | S | 8.6 (all 124) |
| E46 | wall-time slope | P | - |
| E47 | critique fault recall by metric family | D | 8.6 (families) |
| E48 | critique checker recall | D | - |
| E49 | bounded-failure rate | P | - |
| E50 | one-turn repair success | P | - |
| E51 | theory-checker precision and recall | D | checkers used by voice and seam metrics |
| E52 | exact key accuracy, notes-only | D | M3 |
| E56 | R6-007 pass rate per arm | M | M4 |
| E57 | realised-key satisfaction | M | M3 |
| E58 | unexplained midi_sha256 mismatches | P | M12 |
| E59 | composite AUC vs trivial generators | S | M2 |
| E60 | refusal rate, stale non-conflicting | P | - |
| E63 | held-out text-stated attribute satisfaction | M | M4 (scorer of the text-only set not read here; open) |
| E64 | metrics moving under the null control | S | 8.6 (all 124) |
| E65 | silent preset substitutions | P | - |

Totals: M 9, D 9, S 8, P 16 = 42.

### 8.6 Compact register: all 124 registry metrics

E41, E44 and E64 read every registry metric, so all 124 are named by RC1. Columns: kind (registry), unit (registry
`units`), T, Tempo, Instr and MIDI export codes (8.1), and the family block in section 5 plus notes. Every metric
shares section 2: diagnostic, not quality; unknown is not zero; confidence is a count ramp. Velocity relations other
than those noted are `inv` (the metric reads no velocity). Rows marked 8.2 have a detailed entry.

| Metric | Kind | Unit | T | Tempo | Instr | MIDI export | Section; notes |
|---|---|---|---|---|---|---|---|
| harmony.scale_alignment | conformance | ratio 0..1 | inv-k | inv | I0 | XK | 5.1; 8.2; C_W |
| harmony.chord_tone_ratio | conformance | ratio 0..1 | inv-k | inv | I0 | XC | 5.1; 8.2; C_F, C_W, X6, X7 |
| harmony.dissonance_rate | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.1 |
| harmony.cadence_strength | conformance | ratio 0..1 | inv-k | inv | I0 | XC XK XS | 5.1; 8.2; C_W |
| harmony.harmonic_rhythm_regularity | descriptor | ratio 0..1 | inv | inv | I0 | XC | 5.1 |
| harmony.voice_leading_smoothness | conformance | ratio 0..1 | inv | inv | IR | X0 XR | 5.1 |
| harmony.chromaticism | descriptor | ratio 0..1 | inv-k | inv | I0 | XK | 5.1 |
| melody.stepwise_ratio | descriptor | ratio 0..1 | inv | inv | IR | X0 XR | 5.2; 8.2; C_W, X6 |
| melody.leap_recovery | conformance | ratio 0..1 | inv | inv | IR | X0 XR | 5.2; 8.2; C_F, X6; gameable (MG-287) |
| melody.motif_recurrence | descriptor | ratio 0..1 | inv | inv | IR | X0 XR | 5.2; 8.2; C_W, X6, X7 |
| melody.contour_variety | descriptor | ratio 0..1 | inv | inv | IR | X0 XR | 5.2 |
| melody.range_usage | descriptor | ratio 0..1 | inv | inv | IR | X0 XR | 5.2 |
| melody.pitch_entropy | descriptor | ratio 0..1 | inv | inv | IR | X0 XR | 5.2 |
| melody.interval_entropy | descriptor | ratio 0..1 | inv | inv | IR | X0 XR | 5.2; 8.2; X6 (rises under shuffle) |
| melody.phrase_development | conformance | ratio 0..1 | inv | inv | IR | X0 XR | 5.2; 8.2; X6; inflatable (MG-287) |
| rhythm.syncopation | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.3 |
| rhythm.meter_coherence | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.3; 8.2; C_W |
| rhythm.diversity | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.3 |
| rhythm.density_consistency | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.3 |
| rhythm.groove_consistency | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.3; 8.2; C_W (progressive_trance), X7 |
| rhythm.accent_alignment | conformance | ratio 0..1 | inv | inv | I0 | X0 | 5.3; 8.2; C_F, X6; velocity cell wrong (construct checks 3.5) |
| arrangement.register_collisions | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.4; 8.2; X7 (negated) |
| arrangement.role_separation | conformance | ratio 0..1 | inv | inv | I0 | X0 | 5.4; 8.2; C_W, X7; single track = 1.0 |
| arrangement.density_balance | conformance | ratio 0..1 | inv | inv | I0 | X0 | 5.4 |
| arrangement.instrumentation_coverage | conformance | ratio 0..1 | inv | inv | I0 | X0 | 5.4 |
| arrangement.section_contrast | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.4; 8.2; C_W (progressive_trance) |
| arrangement.polyphony | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.4 |
| longform.energy_arc_fit | conformance | ratio 0..1 | inv | inv | I0 | XE XS | 5.5; 8.2; C_W; flat plan = known 0.5 |
| longform.theme_recurrence | conformance | ratio 0..1 | inv | inv | I0 | XM XS | 5.5; 8.2; C_W; unknown for MGL songs |
| longform.final_resolution | conformance | ratio 0..1 | inv-k | inv | I0 | XC XK | 5.5; 8.2; C_W; chord map only |
| longform.repetition_balance | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.5 |
| longform.transition_smoothness | conformance | ratio 0..1 | inv | inv | I0 | XS | 5.5 |
| longform.tension_resolution | conformance | ratio 0..1 | inv | inv | I0 | XC XS | 5.5 |
| longform.form_balance | conformance | ratio 0..1 | inv | inv | I0 | XS | 5.5 |
| expression.velocity_range | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.6; 8.2; C_W; velocity known change |
| expression.velocity_arc | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.6; velocity tol 0.02; 4-bar phase |
| expression.microtiming | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.6 |
| expression.articulation_variety | descriptor | ratio 0..1 | inv | inv | I0 | X0 | 5.6 |
| expression.dynamic_arc_fit | conformance | ratio 0..1 | inv | inv | I0 | XE XS | 5.6; plan conformance; velocity tol 0.02 |
| pitch.range_semitones | descriptor | semitones | inv | inv | I0 | X0 | 5.7 |
| pitch.class_entropy_weighted | descriptor | bits | inv | inv | I0 | X0 | 5.7 |
| pitch.class_transition_entropy | descriptor | bits | inv | inv | I0 | X0 | 5.7 |
| pitch.unique_count | descriptor | pitches | inv | inv | I0 | X0 | 5.7 |
| pitch.repeated_ratio | descriptor | share of transitions | inv | inv | I0 | X0 | 5.7 |
| pitch.register_shift_jsd | descriptor | JS divergence (bits, 0..1) | undecl | inv | I0 | XS | 5.7; octave bands, T undeclared |
| interval.mean_abs | descriptor | semitones | inv | inv | IR | X0 XR | 5.8 |
| interval.leap_ratio | descriptor | share of intervals | inv | inv | IR | X0 XR | 5.8 |
| interval.contour_reversal_rate | descriptor | reversals per contour step | inv | inv | IR | X0 XR | 5.8 |
| interval.longest_repeat | descriptor | intervals | inv | inv | IR | X0 XR | 5.8 |
| interval.gap_fill | conformance | share of leaps | inv | inv | IR | X0 XR | 5.8; 8.2; C_F; rises under shuffle (MG-287) |
| interval.transition_entropy | descriptor | bits | inv | inv | IR | X0 XR | 5.8 |
| harmony.chord_tone_duration | conformance | share of sounding time | inv-k | inv | I0 | XC | 5.9 |
| harmony.accented_nct_resolution | conformance | share of accented non-chord tones | inv-k | inv | IR | XC XR | 5.9 |
| harmony.change_rate | descriptor | chord changes per bar | inv-k | inv | I0 | XC | 5.9 |
| harmony.common_tone_retention | descriptor | share of pitch classes kept | inv-k | inv | I0 | XC | 5.9 |
| harmony.progression_entropy | descriptor | bits | inv-k | inv | I0 | XC | 5.9 |
| harmony.cadence_coverage | conformance | share of phrase ends | inv-k | inv | I0 | XC XK | 5.9 |
| voice.assignment_cost | descriptor | semitones per transition | inv | inv | I0 | X0 | 5.10 |
| voice.outer_contrary_motion | descriptor | share of outer-voice transitions | inv | inv | I0 | X0 | 5.10 |
| voice.crossing_rate | descriptor | share of part-pair observations | inv | inv | I0 | X0 | 5.10 |
| voice.spacing_wide_rate | descriptor | share of sonorities | inv | inv | I0 | X0 | 5.10 |
| voice.unresolved_tendency | descriptor | share of tendency tones | inv-k | inv | I0 | XC XK | 5.10 |
| voice.parallel_perfect_rate | descriptor | share of moving voice pairs | inv | inv | I0 | X0 | 5.10 |
| tension.pc_dispersion | descriptor | 1 - resultant length (0..1) | inv | inv | I0 | X0 | 5.11 |
| tension.centroid_motion | descriptor | circle-of-fifths distance per window change (0..2) | inv | inv | I0 | X0 | 5.11 |
| tension.key_distance | descriptor | circle-of-fifths distance (0..2) | inv | inv | I0 | XK | 5.11 |
| tension.curve_correlation | descriptor | correlation -1..1 | inv | inv | I0 | XE XK XS | 5.11 |
| tension.resolution_lag | descriptor | bars | inv | inv | I0 | XK | 5.11 |
| rhythm.onset_entropy | descriptor | bits | inv | inv | I0 | X0 | 5.12 |
| rhythm.ioi_median | descriptor | quarter notes | inv | inv | I0 | X0 | 5.12 |
| rhythm.duration_entropy | descriptor | bits | inv | inv | I0 | X0 | 5.12 |
| rhythm.lhl_syncopation | descriptor | metrical levels per onset pair | inv | inv | I0 | X0 | 5.12 |
| rhythm.pattern_similarity | descriptor | share | inv | inv | I0 | X0 | 5.12 |
| rhythm.metric_accent_alignment | descriptor | correlation -1..1 | inv | inv | I0 | X0 | 5.12 |
| groove.kick_bass_alignment | descriptor | share of kick and bass onsets | inv | inv | IR | X0 XR | 5.13 |
| groove.complementary_coverage | descriptor | share of the busiest part's empty slots | inv | inv | I0 | X0 | 5.13 |
| groove.accent_agreement | descriptor | correlation -1..1 | inv | inv | I0 | X0 | 5.13 |
| groove.onset_collision_density | descriptor | share of occupied slots | inv | inv | I0 | X0 | 5.13 |
| groove.timing_deviation | descriptor | milliseconds | inv | eq(x1/f) | I0 | XT | 5.13; tempo equivariant; ms |
| texture.polyphony_mean | descriptor | pitches | inv | inv | I0 | X0 | 5.14 |
| texture.polyphony_variance | descriptor | pitches squared | inv | inv | I0 | X0 | 5.14 |
| texture.empty_beat_rate | descriptor | share of beats | inv | inv | I0 | X0 | 5.14 |
| texture.sustained_overlap | descriptor | share of onset times | inv | inv | I0 | X0 | 5.14 |
| texture.register_occupancy | descriptor | octave bands | undecl | inv | I0 | X0 | 5.14; octave bands, T undeclared |
| texture.active_track_variance | descriptor | tracks squared | inv | inv | I0 | X0 | 5.14 |
| texture.density_arc | descriptor | correlation -1..1 | inv | inv | I0 | X0 | 5.14 |
| form.self_similarity_mean | descriptor | similarity 0..1 | inv | inv | I0 | X0 | 5.15 |
| form.repeated_block_coverage | descriptor | share of bars | inv | inv | I0 | X0 | 5.15 |
| form.section_contrast | descriptor | dissimilarity 0..1 | inv | inv | I0 | XS | 5.15 |
| form.motif_recurrence | descriptor | share of bars | inv | inv | I0 | X0 | 5.15 |
| form.boundary_novelty | descriptor | novelty -1..1 | inv | inv | I0 | XS | 5.15 |
| form.phrase_length_entropy | descriptor | bits | inv | inv | IR | X0 XR | 5.15 |
| development.motif_edit_distance | descriptor | edits per cell (0..4) | inv | inv | IR | X0 XR | 5.16 |
| development.transformation_diversity | descriptor | classes (0..7) | inv | inv | IR | X0 XR | 5.16 |
| development.thematic_return_timing | descriptor | quarter notes | inv | inv | IR | X0 XR | 5.16 |
| development.novelty_ratio | descriptor | share of windows | inv | inv | IR | X0 XR | 5.16 |
| development.repetition_balance | conformance | 0..1 | inv | inv | IR | X0 XR | 5.16; built-in optimum r = 0.5 |
| expressive.velocity_contour_correlation | descriptor | correlation -1..1 | inv | inv | IR | X0 XR | 5.17 |
| expressive.dynamic_range | descriptor | velocity steps | inv | inv | I0 | X0 | 5.17; velocity known change |
| expressive.articulation_ratio | descriptor | gate ratio 0..1 | inv | inv | I0 | X0 | 5.17 |
| expressive.tempo_deviation | descriptor | relative deviation | inv | inv(1e-4) | I0 | XT | 5.17; reads tempo map only |
| expressive.phrase_end_lengthening | descriptor | ratio | inv | inv | IR | X0 XR | 5.17 |
| expressive.accent_consistency | descriptor | share of velocity variance | inv | inv | I0 | X0 | 5.17 |
| audio.rms_dbfs | descriptor | dBFS (digital full scale, not loudness) | undecl | undecl | IA | XA | 5.18 |
| audio.peak_dbfs | descriptor | dBFS (sample peak, not true peak) | undecl | undecl | IA | XA | 5.18 |
| audio.clipping_ratio | descriptor | ratio 0..1 | undecl | undecl | IA | XA | 5.18 |
| audio.crest_factor_db | descriptor | dB | undecl | undecl | IA | XA | 5.18 |
| audio.silence_fraction | descriptor | ratio 0..1 | undecl | undecl | IA | XA | 5.18 |
| audio.transient_density | descriptor | transients per second | undecl | chg(up for f>1) | IA | XA | 5.18 |
| audio.spectral_centroid_hz | descriptor | Hz | chg(up for k>0) | undecl | IA | XA | 5.18 |
| song.hook_recurrence | descriptor | share of hook interval positions 0..1 | inv | inv | IR | XS XR | 5.19 |
| song.hook_distinctiveness | descriptor | share 0..1 | inv | inv | IR | XS XR | 5.19 |
| song.melody_chord_tone_time | guard | share of melody note time 0..1 | inv-k | inv | IR | XC XR | 5.19; 8.2; shares the E29 chord-fit rule |
| song.melody_strong_beat_chord_tones | guard | share of strong-beat melody notes 0..1 | inv-k | inv | IR | XC XR | 5.19; guard |
| song.melody_in_scale_time | guard | share of melody note time 0..1 | inv-k | inv | IR | XK XR | 5.19; guard |
| song.melody_fit_section_min | guard | share 0..1 | inv-k | inv | IR | XC XS XR | 5.19; guard |
| song.section_contrast | descriptor | contrast 0..1 | inv | inv | I0 | XS | 5.19 |
| song.energy_curve_fit | guard | fit 0..1 | inv | inv | I0 | XE XS | 5.19; guard; plan conformance; velocity undeclared |
| seam.pitch_jump | descriptor | semitones | inv | inv | IR | XS XR | 5.20 |
| seam.density_step | descriptor | ratio 0..1 | inv | inv | I0 | XS | 5.20 |
| seam.harmonic_continuity | descriptor | similarity 0..1 | inv | inv | I0 | XS | 5.20 |
| seam.cadence_at_boundary | descriptor | share of boundaries | inv-k | inv | I0 | XS | 5.20; 8.2; E17 primary |
| seam.closing_long_note | descriptor | share of boundaries | inv | inv | IR | XS XR | 5.20; by_construction for the MG-760 arm |
| seam.closing_tonic | descriptor | share of boundaries | inv-k | inv | IR | XS XR | 5.20; by_construction for the MG-760 arm |

### 8.7 Coverage

Named metrics are those the manuscript names (sections 3.7, 5.2, 5.3, 5.5, 5.6, 5.7, 5.8, 8.1, 8.2), those an RC1
primary reads directly, through a composite or through E41, E44 and E64 (which read every registry metric), and the
CS-1 endpoints and scope checks.

- Registry metrics named directly by the manuscript or an RC1 primary: 21 (13 in the manuscript, counting X7's five
  objectives from technical report section 6.7; 18 in RC1 primaries and composites; union 21). Detailed rows: **21 / 21**.
- All registry metrics (named through E41, E44, E64): compact rows **124 / 124**.
- Measures outside the registry: **16 / 16** (M1-M16).
- CS-1 endpoints and scope checks: **10 / 10** (E1-E10; the withdrawn chord check not counted).
- RC1 primary lines mapped to a class and a register row: **42 / 42**.

**Coverage line: metrics covered / metrics named = 150 / 150** (124 registry + 16 other measures + 10 CS-1). Covered
means documented on the six REV-12 fields. It does not mean validated: construct evidence still exists for only 8
registry metrics (section 2), and no metric has listener evidence.

### 8.8 What stays open

1. **Post-run.** E07 (export loss per field), E09 (seed SD, ICC), E41 (relation verdicts, including the wrong
   accent_alignment velocity cell), E44 (redundancy), E59 (composite vs trivial generators) and E64 (null control)
   fill the sensitivity, reliability and invariance cells. Their outputs were not read.
2. **Not run.** E43 is holdout_sealed. No per-metric graded construct sensitivity will exist from this window.
3. **Instrument invariance is undeclared for every metric.** MG-712 has no program-change relation. A Round 8 item under
   CS-8 could add one (proposal only; no MG id here).
4. **P, D_lock and E have no code in RC1.** They wait for MG-1102 and MG-1045 (findings-backlog FB-002, FB-003).
5. **Smaller unknowns** found in this pass: the chord labeller's voice reading behind seam.cadence_at_boundary; the
   handling of off-grid onsets in rhythm.groove_consistency; the E02 segmenter's invariances; the E63 text-only
   attribute scorer; which tracks count in the CS-1 density scope check; the invariances of the E04, E31 and E32
   detectors.
6. **Engineering finding (card text).** The form and expressive card texts name a melody-line rule their code does
   not use (section 7, item 5 correction). Proposed as a card-text fix with no metric change, for Round 8.
