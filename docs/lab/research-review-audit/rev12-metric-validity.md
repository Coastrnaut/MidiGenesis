# REV-12: what each metric measures, and what we do not know

Review item: `docs/lab/research-review.md:443` (REV-12, P1, Research). Acceptance: document what each metric measures,
its sensitivity, invariance, specificity, unknowns and format loss, with no aesthetic inference.

Status: research audit, read-only. Written 2026-12-09 from the research/paper worktree. Nothing was built or run.
No registered entry text was changed. No result of the current exploratory runs is used or predicted here.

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
6. **Gaming under strong optimisation.** MG-287 used a weak random-mutation search. Leap recovery and accent alignment
   were already gameable. A stronger optimiser could inflate metrics marked resistant (`validity-study.md:104-105`).
7. **Confidence is not reliability.** Confidence is a count ramp. Per-metric reliability needs E09-style seed variance
   and test-retest data across briefs, reported per metric.
8. **Listener agreement.** No metric has listener evidence. Any future link to perception needs a separate,
   consented study; until then every metric stays diagnostic.
