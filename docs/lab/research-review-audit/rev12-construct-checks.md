# REV-12 follow-up: 0 USD construct checks for the metrics the primaries use

Status: research design, 2026-12-09, research/paper worktree (source read at 254e1ea0c). Read-only. Nothing was built,
run or registered. No RC1 output was opened. No value below predicts an RC1 result. Every number is a hand
computation on a constructed fixture.

Inputs: [rev12-metric-validity.md](rev12-metric-validity.md) (8 of 124 metrics have construct evidence);
[rev10-fidelity-and-oracles.md](rev10-fidelity-and-oracles.md) (oracle grades, O1-O6, goldens G1-G17);
[rev14-candidate-studies.md](rev14-candidate-studies.md) CS-8; the CS-1 protocol draft
[rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) §4 and §10;
`docs/lab/round6/experiments-r6.md` (every "Primary metric" line); the metric source in `src/analysis` and
`src/evolution`.

Owner rule for every card: research designs the fixture and the expected values (this file). Engineering builds them.
The independent side (hand formula port, oracle) is written by a separate author under rules R1-R7 of
`docs/lab/round8/oracle-independence.md`. Every check is offline and costs 0 USD.

No aesthetic inference: a pass on any check below says the metric computes what its card says on known input. It says
nothing about how a song sounds.

## 1. What the primaries actually depend on

I read the 42 "Primary metric" lines and followed each one into the code it calls. Two findings change the picture.

**Finding 1. There are two different "composites".**
- **C_F, the fitness composite.** `studio lab rank --ranker composite` with no `--objectives` uses
  `bench::fitnessMetrics()` (`src/evolution/lab_commands.cpp:427-428`). That list is the Conformance-kind members of
  `defaultOfflineCriticMetrics()` (`src/evolution/comparative_benchmark.cpp:207-214`,
  `src/evolution/critic_guided.cpp:290-291`): melody.leap_recovery, interval.gap_fill, harmony.chord_tone_ratio,
  rhythm.accent_alignment. Score = equal-weight mean of the known values; unknowns are left out
  (`src/analysis/ranking.cpp:120-139`, rule text `:32-35`). E09 (`scripts/experiments/e09/analysis.py:52`) and E11
  (`scripts/experiments/e11/analysis.py:65`) call it this way.
- **C_W, the weight-profile composite.** `compositeScore` (`src/analysis/analysis.cpp:734-750`) over the 11 common
  weights (`:637-641`) plus genre extras (`:654-671`). Unknown metrics are dropped and the rest renormalised. E10
  campaigns use it with the song's preset profile (`src/evolution/campaign.cpp:44`, `:145-151`). E59 uses
  `analyze --all --composite` (`scripts/experiments/e59/analysis.py:42`); an imported SMF has no preset, so the default
  profile progressive_trance applies (`analysis.cpp:724-732`, `include/midigenesis/generators/preset_alias.h:15`).

So "the composite" in E09 and E11 is four metrics, three of which REV-12 already lists as gameable or failed
(leap_recovery, gap_fill, accent_alignment) and one of which reads the system's own chord map (chord_tone_ratio).

**Finding 2. None of the composite's metrics has an independent port.** `tests/oracles/metric_family` recomputes the
round-2 families (pitch, interval, harmony.ext, voice, tension, rhythm.ext, groove, texture, form, development,
expressive, audio). It has interval.gap_fill. It has none of the 39 baseline metrics, so none of the 11 C_W metrics
and only one of the 4 C_F metrics.

### 1.1 Dependency count

Counts are RC1 primaries (of 42 registered entries) whose verdict changes if the metric is wrong. E41, E44 and E64 read
every registry metric, so each metric gets +3 from them; they are not repeated per row. E43 (all construct metrics) is
held and not counted. E03 (own measures in `tools/evidence/entries/e03.cpp:123-160`), E02 (own segmentation script),
E04/E31/E32 (motif finder, guard) use no registry metric and are out of scope here.

| Rank | Metric or measure | RC1 primaries | 400 USD study (CS-1) | Independent side today |
|---|---|---|---|---|
| 1 | Realised key, notes-only Krumhansl-Kessler (`src/analysis/key_estimate.cpp:79-151`) | 8: E10, E11 (R6-007 pass), E17 (seam key), E29, E52 (target itself), E56, E57, E63 | scope check "key and mode" | theory reference `estimate_key` (Python, MG-728 blind); C++ port `mg_oracle_theory` planned |
| 2 | harmony.chord_tone_ratio | 4: E09, E11 (C_F); E10, E59 (C_W) | none | none |
| 3 | C_F fitness composite (aggregate) | 2: E09, E11 | none | none |
| 4 | C_W weight-profile composite (aggregate) | 2: E10, E59 | none | none |
| 5 | rhythm.accent_alignment | 2: E09, E11 (+E10 on rock profiles, `analysis.cpp:667`) | none | none |
| 6 | melody.leap_recovery | 2: E09, E11 (+E10 on classical, `:658`) | none | none |
| 7 | interval.gap_fill | 2: E09, E11 | none | `tests/oracles/metric_family` |
| 8 | melody.motif_recurrence | 2: E10, E59 | none | none |
| 9 | harmony.scale_alignment | 2: E10, E59 | none | none |
| 10 | rhythm.meter_coherence | 2: E10, E59 | none | none |
| 11 | arrangement.role_separation | 2: E10, E59 | none | none |
| 12 | longform.energy_arc_fit | 2: E10, E59 | none | none |
| 13 | harmony.cadence_strength, longform.final_resolution | 2 each: E10, E59 | none | none |
| 14 | seam.cadence_at_boundary and the realised chord labeller | 1: E17 (+E29 secondary) | scope check "named chord at a named bar" | theory reference `check_cadences` |
| 15 | Chord fit chord_tone_time (`src/analysis/metric_song.cpp:222-240`) | 1: E29 (`src/orchestration/autonomy_loop.cpp:261`) | none | none |
| - | Short cards (section 3.16): melody.stepwise_ratio, expression.velocity_range, longform.theme_recurrence (E10, E59); rhythm.groove_consistency, arrangement.section_contrast (E59 default profile, E10 by profile); R6-007 tempo, metre, length, section fields (E10, E11, E56, E63) | 1-4 | tempo, bar count | hand formula |

CS-1's primaries P, D_lock and E are note-tuple diffs, not registry metrics. Their goldens are G1-G17 in rev10 and are
not repeated here. CS-1 still depends on rows 1 and 14 through its scope checks (protocol draft §4.2, §10).

## 2. Shared fixture conventions

- PPQ 480, metre 4/4 unless stated, 120 BPM, declared key C major unless stated. One beat = 480 ticks, one bar = 1920.
- A note is (pitch, onset tick, duration ticks, velocity). Pitch 60 = C4.
- "Lead track" = role Lead, channel 1. "Drums" = role Drums, channel 10. "Piano" = role Piano, program 0.
- Chord map entries are (start tick, duration, root pc, pitch-class set).
- Native fixtures are built in memory as a `Composition`. "SMF variant" = written by the product writer and read back
  by the product reader. When no key signature is written, the reader keeps the default C major
  (`include/midigenesis/core/score.h:99-101`). Without markers there are no sections. Roles come from
  `inferRole` (`src/midi/smf.cpp:438-450`); program 0 gives Piano.
- Each fixture gets a sha256 in its test, as rev10 §10 asks for goldens.
- Product values must equal the hand values to 1e-9 unless a tolerance is stated.

## 3. Check cards

Each card: claim, formula (file:line), failure modes, planted cases with hand values, independent check, what counts
as invalid, owner and effort.

### 3.1 Realised key, notes-only (rank 1; 8 RC1 primaries plus CS-1)

- **Claims to measure.** The key the notes imply, from a duration-weighted pitch-class histogram, without the chord
  map.
- **Formula.** Histogram h[pc] += duration over non-drum tracks (`key_estimate.cpp:86-92`). Pearson r of h with the
  KK major and minor profiles rotated to each of 24 keys (`:99-111`, profiles `:18-19`). Argmax. Empty or flat input
  sets `defined = false` but still returns a legacy key of C major (`:113-127`). The analysis wrapper returns that
  legacy key (`src/analysis/analysis.cpp:219-225`). The R6-007 verdict uses it
  (`src/analysis/brief_adherence.cpp:717-733`): major/minor targets need tonic and mode family equal; any other mode
  uses a pitch-class-set rule.
- **Failure modes.**
  1. Empty or flat input reads as C major, so a C major target passes with no evidence.
  2. A modal target (dorian, mixolydian) is judged by pitch-class set only. The tonic is never checked.
  3. Unweighted diatonic material resolves to the major reading. A minor brief written without tonic emphasis fails.
  4. One key per song. Modulating songs get one label.
- **Planted cases (hand-computed).** KK major sum 41.79, mean 3.4825, centred sum of squares 19.146225 (root 4.375640).
  KK minor sum 44.51, mean 3.709167, centred sum of squares 16.007092 (root 4.000887). For a 0/1 histogram with k
  ones, r = (sum of profile at those degrees - k x mean) / (sqrt(k - k^2/12) x root).

  | Case | Notes (one Piano track, velocity 80) | Expected |
  |---|---|---|
  | K1 triad | C4, E4, G4, each 1920 ticks, onsets 0, 1920, 3840 | C major r = 5.4725 / 6.56346 = 0.83378; runner-up E minor r = 4.5625 / 6.00133 = 0.76025; margin 0.07353. A minor r = 0.390330 (corrected 2026-12-09; the earlier 0.36200 was a slip, found by the MG-1106 golden pass and rechecked by hand). The argmax and margin are unchanged. |
  | K2 white keys | C4 D4 E4 F4 G4 A4 B4, 480 each, consecutive | C major r = 5.6525 / 7.47288 = 0.75640; A minor 0.71213; G major 0.67744. |
  | K0 empty | Drums track only, 8 kicks | `defined = false`, reason "empty"; legacy key C major, score 0. |
  | K-flat | 12 chromatic pitches 60..71, 480 each | `defined = false`, reason "flat_distribution"; legacy C major. |

  R6-007 verdicts on these fixtures: K0 and K-flat with target C major give **pass** (failure mode 1). K2 with target
  A minor gives fail; with target D dorian gives pass (failure modes 2 and 3). K1 with target C major gives pass.
- **Independent check.** Convergent: `scripts/experiments/theory_reference/theory_reference.py` `estimate_key`
  with profile kk and duration input, and later the `mg_oracle_theory` port. All 24 scores equal to 1e-9 on K1, K2.
  Divergent: profile temperley on K1 and K2; report argmax agreement, no pass line.
- **Invalid if.** The product disagrees with the hand r values or argmax; or the oracle disagrees with the product on
  any of the 24 scores beyond 1e-9. Failure modes 1-3 are expected behaviour of the current code. They make the key
  verdict invalid as an adherence measure on such input. The fix is a verdict rule change (an undefined key is
  not_estimable, never pass), filed as a Round 8 item, not a change to a registered RC1 entry.
- **Owner and effort.** Research: done here, 0.5 h review. Engineering: 3 h (four fixtures, product verdicts, oracle
  comparison).

### 3.2 harmony.chord_tone_ratio (rank 2; 4 RC1 primaries)

- **Claims.** Share of on-beat notes that belong to the sounding chord.
- **Formula.** Pitched notes with start % beat == 0 inside a chord-map span; hit if the pitch class is in that span's
  set (`analysis.cpp:250-261`). Unknown with no chord map or no on-beat note.
- **Failure modes.** Reads the system's own chord map, so it measures note-map agreement, not heard harmony. Off-beat
  notes never count. A 1-tick offset of every note makes it unknown. Lost after SMF re-import (no chord map).
- **Planted cases.** CT1: Lead track, 16 quarter notes from tick 0, velocity 80, pitches
  60 64 67 69 | 60 62 64 67 | 67 71 74 72 | 71 74 67 65. Chord map C major {0,4,7} ticks 0-3840, G major {7,11,2}
  ticks 3840-7680.

  | Variant | Change | Expected |
  |---|---|---|
  | CT1 | none | 12 / 16 = 0.75 (3 hits per bar); confidence 0.25 |
  | CT1-late | every onset +1 tick | unknown, "no on-beat notes" |
  | CT1-map | chord map F major {5,9,0} for the whole song | hits 2+1+1+1 = 5 / 16 = 0.3125 |
  | CT1-off | each quarter becomes two eighths: original pitch at the beat (240 ticks), C#4 off-beat (240 ticks) | still 0.75 |
  | CT1-smf | SMF round trip | unknown, "no chord map" |
- **Independent check.** Convergent: a hand port of the formula must give 0.75, 0.3125 and 0.75. Divergent:
  song.melody_chord_tone_time on CT1-off = on-chord time 12 x 240 / 32 x 240 = 0.375, while chord_tone_ratio stays
  0.75. This shows the metric ignores half the sounding time.
- **Invalid if.** Product differs from any hand value. Construct invalid for "harmony heard" by design, since CT1-map
  moves it with the notes unchanged; record that on the card, do not "fix" it in RC1.
- **Owner and effort.** Engineering 2 h; research 0.5 h.

### 3.3 C_F fitness composite (rank 3; E09, E11)

- **Claims.** Implicitly "fitness"; the ranker note says trade-offs between objectives, not quality.
- **Formula.** Mean over known values of leap_recovery, gap_fill, chord_tone_ratio, accent_alignment, weight 1 each,
  sense "more" (`ranking.cpp:66-79`, `:120-139`).
- **Failure modes.** Rewards a repeated note: no leaps gives leap_recovery 1.0; gap_fill drops out as unknown;
  all-on-beat notes give accent 0.5. Shares the name "composite" with C_W.
- **Planted cases.**

  | Case | Fixture | Component values | C_F |
  |---|---|---|---|
  | F-rep | Lead, 32 quarter notes C4, velocity 80; chord map C major for 8 bars | leap 1.0 (no leaps), gap_fill unknown, chord_tone 1.0, accent 0.5 (no off-beat notes) | (1 + 1 + 0.5) / 3 = **0.8333** |
  | F-CT1 | CT1 from 3.2 | leap 0.5 (the -9 is recovered by +2, the -7 is not), gap_fill 0.5 (the -9 is half-filled after +2 +2 +3, the -7 has one interval left and is not), chord_tone 0.75, accent 0.5 | (0.5 + 0.5 + 0.75 + 0.5) / 4 = **0.5625** |

  CT1 intervals: +4 +3 +2 -9 +2 +2 +3 0 +4 +3 -2 -1 +3 -7 -2.
- **Independent check.** Convergent: a separate script computes the four components from the note lists and averages
  them. Divergent: report C_F next to C_W on the same fixtures, labelled as two different quantities.
- **Invalid if.** Product differs from 0.8333 or 0.5625. A construct result: if the repeated-note fixture outranks a
  varied melody, C_F cannot be read as "more musical" or "better", and E09/E11 text must call it the "fitness
  composite (4 metrics)".
- **Owner and effort.** Engineering 2 h; research 0.5 h, plus a wording note for the paper.

### 3.4 C_W weight-profile composite (rank 4; E10, E59)

- **Claims.** A guard score under a genre profile; "not a measure of musical quality"
  (`src/evolution/staged_campaign.cpp:308`).
- **Formula.** score = sum(w x v) / sum(known w); coverage = known w / total w (`analysis.cpp:734-750`). Common weights
  scale_alignment 2, chord_tone_ratio 2, cadence_strength 1, motif_recurrence 2, stepwise_ratio 1, meter_coherence 1,
  role_separation 1, energy_arc_fit 2, theme_recurrence 1, final_resolution 1, velocity_range 1 (`:637-641`).
  progressive_trance adds groove_consistency 2 and section_contrast 1 (`:654`).
- **Failure modes.**
  1. After SMF import, chord-map, motif and section metrics go unknown and the score renormalises over what is left.
     Native and imported scores are different quantities.
  2. Trivial material scores high on the survivors (motif_recurrence, meter_coherence, groove_consistency, single
     track role_separation).
  3. Flat planned energy (the SMF default) gives energy_arc_fit 0.5, a known value, not unknown (3.12).
  4. progressive_trance declares a syncopation target 0.3 but gives syncopation no weight, so the target is never
     used (`:654`; targets apply only inside the weight loop, `:737-745`).
- **Planted cases (SMF variants, one Piano track, velocity 80, 8 bars, no key signature, no markers).** Known: scale 2,
  motif 2, stepwise 1, meter 1, role 1, velocity 1, groove 2 = weight 10 of 18; coverage 0.5556. Unknown: chord_tone,
  cadence, energy_arc, theme, final_resolution, section_contrast.

  | Case | Notes | Known values | C_W |
  |---|---|---|---|
  | W-chord | C4 E4 G4 struck on every beat, 480 ticks | scale 1, motif 1 (top line G4 repeated, all intervals 0), stepwise 0 (no moving interval), meter 1, role 1 (single track), velocity 0, groove 1 | (2+2+0+1+1+0+2) / 10 = **0.80** |
  | W-arp | C4 E4 G4 E4 repeated as eighths, 240 ticks | scale 1, motif 1 (four rotating 4-grams, all recur), stepwise 0 (intervals +4 +3 -3 -4), meter 0.5, role 1, velocity 0, groove 1 | (2+2+0+0.5+1+0+2) / 10 = **0.75** |

  These are fixture values. They resemble two of E59's controls but are not a prediction of E59.
- **Independent check.** Convergent: separate script, same weights, same unknown rule. Divergent: the same song
  scored native and via SMF; report both scores and both coverages.
- **Invalid if.** Product differs from 0.80 or 0.75 or from coverage 10/18. Construct warning, not a code defect:
  any reference song whose SMF-route C_W falls below 0.75 is ranked below a looping arpeggio by this instrument.
- **Owner and effort.** Engineering 3 h (SMF route through the same importer E59 uses,
  `src/workspace/legacy_import.cpp`; confirm it reads keys, markers and roles as `smf.cpp` does). Research 1 h.

### 3.5 rhythm.accent_alignment (rank 5)

- **Claims.** Beats are louder than off-beats.
- **Formula.** Over every note of every track, drums included: 0.5 + (mean on-beat velocity - mean off-beat velocity)
  / 64, clamped to [0, 1]; on-beat = tick-in-bar % beat == 0; 0.5 with confidence 0.2 if one side is empty
  (`analysis.cpp:384-409`). Declared near-invariant to velocity x0.82 with tolerance 0.05
  (`src/analysis/metric_relations_data.cpp:121`, `:169`).
- **Failure modes.** The declared velocity relation contradicts the formula: the change is 0.18 x |d| / 64, which
  exceeds 0.05 when the on/off difference |d| > 17.8 (before rounding and clamping). Clamping hides the change for
  |d| >= 32. A loud kick drum makes a flat melody "accented". In 6/8 the beat is an eighth
  (`src/core/time.cpp:73-76`), so an eighth grid has no off-beats and the value is 0.5.
- **Planted cases.**

  | Case | Fixture | Expected |
  |---|---|---|
  | A1 | Lead, 64 eighths C4 (240 ticks); on-beat velocity 92, off-beat 68 | 0.5 + 24/64 = 0.875 |
  | A1 x0.82 | velocities 75 and 56 (round half up) | 0.5 + 19/64 = 0.796875; change 0.078 > 0.05 |
  | A1 x0.82 trunc | velocities 75 and 55 | 0.8125; change 0.0625 > 0.05 |
  | A2 | A1 rhythm, all velocity 80, plus Drums: 32 kicks (pitch 36) on beats, velocity 120 | on-beat mean (32x80 + 32x120)/64 = 100, off-beat 80: 0.8125. Without drums: 0.5 |
  | A3 | on 100, off 60, then x0.82 (82, 49) | 1.0 and 1.0 (clamped); change 0 |
  | A4 | A1 notes in 6/8 | no off-beat notes: 0.5, confidence 0.2 |
- **Independent check.** Convergent: hand port. Divergent: the oracle's rhythm.metric_accent_alignment
  (`tests/oracles/metric_family/families.cpp:915`) on A1 and A2; report whether it also reads A2's drums.
- **Invalid if.** Product differs from the table. The relation cell `mg287_vel_acc` is invalid for any song with
  |d| > 17.8; A1 is the counterexample. Record it before reading E41's relation verdicts, as a known cell error.
- **Owner and effort.** Engineering 2 h; research 0.5 h (relation-table note).

### 3.6 melody.leap_recovery (rank 6)

- **Claims.** Leaps are answered by a contrary step.
- **Formula.** Melody-line intervals; leap |iv| > 4; recovered if the next |iv| <= 2 with opposite sign; recovered /
  leaps; 1.0 with confidence 0.3 when there are no leaps (`analysis.cpp:322-333`). Melody line rule MG-617
  (`src/analysis/metric_interval.cpp:15-38`, `:67-79`).
- **Failure modes.** No leaps scores the maximum. Gameable by appending a step after each leap (MG-287). MG-287 and X6
  disagree on shuffle sensitivity; cause unknown.
- **Planted cases.** LR-a = CT1 melody: 1 of 2 leaps recovered = 0.5. LR-b = C major scale up, 8 quarter notes: no
  leaps = 1.0 (confidence 0.3). LR-c = 60 69 74 62 64 (iv +9 +5 -12 +2): only -12 is recovered: 1/3 = 0.3333.
  LR-d = LR-c with a step inserted after each leap (60 69 67 72 70 58 60): iv +9 -2 +5 -2 -12 +2, all three leaps
  recovered: 1.0.
- **Independent check.** Convergent: hand port. Divergent: interval.gap_fill (oracle exists) on the same fixtures;
  report where the two disagree.
- **Invalid if.** Product differs from the hand values. Construct: LR-b = 1.0 and LR-d = 1.0 show the metric rewards
  absence of leaps and trivial patching; card text must say so.
- **Owner and effort.** Engineering 1 h; research 0.25 h.

### 3.7 interval.gap_fill (rank 7)

- **Claims.** Leaps are followed by contrary motion filling at least half the gap.
- **Formula.** For each leap |iv[k]| >= 5 with a following interval: cum += -sign(iv[k]) x iv[m] for m = k+1..k+3;
  filled when 2 x cum >= |iv[k]|; unknown with no such leap (`metric_interval.cpp:202-218`). The sum is net motion,
  not the sum of contrary moves.
- **Failure modes.** Random zig-zag lines fill almost every leap. MG-287: shuffle raised it (r +0.67). The card text
  ("cumulative motion opposite") does not say net vs contrary-only.
- **Planted cases.**

  | Case | Melody (quarter notes) | Expected |
  |---|---|---|
  | GF-a | 60 69 70 68 65 (iv +9 +1 -2 -3) | net cum -1, 1, 4; 8 < 9: not filled: 0.0. (A contrary-only reading would give 5 and fill.) |
  | GF-b | 60 69 67 65 64 (iv +9 -2 -2 -1) | cum 2, 4, 5; 10 >= 9: filled: 1.0 |
  | GF-ord | 60 62 64 65 67 69 71 72 79 81 | one leap (+7, then +2): not filled: 0.0 |
  | GF-perm | 72 60 69 62 71 64 79 65 81 67 (a fixed permutation of GF-ord) | 8 leaps with a following interval, all filled at the first step: 1.0 |
- **Independent check.** Convergent: `tests/oracles/metric_family` interval.gap_fill must equal all four values.
- **Invalid if.** Any product/oracle/hand difference. Construct: GF-perm 1.0 vs GF-ord 0.0 is a planted known-groups
  inversion. It confirms MG-287 on constructed input. The metric then cannot be read as tracking melodic order.
- **Owner and effort.** Engineering 1 h; research 0.25 h.

### 3.8 melody.motif_recurrence (rank 8)

- **Claims.** Recurring four-interval figures.
- **Formula.** Interval 4-grams of the melody line; occurrences of grams seen more than once / all 4-gram occurrences
  (`analysis.cpp:334-337`). Rhythm-blind, exact intervals.
- **Failure modes.** A repeated note or any short loop gives 1.0. One changed interval in a transposed motif breaks the
  match.
- **Planted cases.** MR-a: C major scale up, 8 notes (iv 2 2 1 2 2 2 1): 4 distinct grams: 0.0. MR-b: 32 repeated C4:
  1.0. MR-c: W-arp line: 1.0. MR-d: motif 60 64 62 65 64 then the same +7: 67 71 69 72 71 (iv +4 -2 +3 -1 +3 +4 -2 +3
  -1): grams (4,-2,3,-1) twice out of 6: 0.3333.
- **Independent check.** Convergent: hand port. Divergent: oracle interval.longest_repeat on MR-b and MR-d (both reach
  their normalised maximum 1.0; the port shares the loop flaw, so it is not a construct oracle).
- **Invalid if.** Product differs from the hand values. Construct: MR-b (no motif) > MR-d (a clear transposed motif).
  The card must say "recurrence of interval patterns, including trivial loops".
- **Owner and effort.** Engineering 1 h; research 0.25 h.

### 3.9 harmony.scale_alignment (rank 9)

- **Claims.** Note time inside the declared scale.
- **Formula.** Duration in scale / total duration over pitched notes; scale = `Composition.key` only, fallback major
  (`analysis.cpp:246-249`; card `src/analysis/metric_registry.cpp:91-93`). Key changes are not read.
- **Failure modes.** Reads the declared key, not the notes. Ignores key changes. After SMF V2 a modal key is
  approximated by the signature (`src/midi/smf.cpp:367-373`), which changes the scale.
- **Planted cases.**

  | Case | Fixture | Expected |
  |---|---|---|
  | SA-1 | C4 480, F#4 240, G4 480; key C major | 960 / 1200 = 0.80 |
  | SA-1G | same notes, key G major | 1.0 |
  | SA-2 | bar 1: C D E F (480 each); bar 2: G A B F# (480 each); key map C major, then G major at bar 2 | 7/8 = 0.875 (key change ignored); a key-map-aware hand value is 1.0 |
  | SA-3 | D4 E4 F4 G4 A4 B4 C5 D5, 480 each; key D dorian; native, then SMF V2 | native 1.0; after round trip, if the signature reads D minor, B4 is outside: 7/8 = 0.875 (engineering records the actual imported key) |
- **Independent check.** Convergent: hand port with the theory reference scale tables. Divergent: run with the
  notes-only key (3.1) in place of the declared key; report the gap.
- **Invalid if.** Product differs from 0.80, 1.0, 0.875. Construct: SA-1 vs SA-1G shows it measures note-key
  agreement with a declaration. It cannot separate a song from its brief's key error.
- **Owner and effort.** Engineering 2 h (SMF variant); research 0.25 h.

### 3.10 rhythm.meter_coherence (rank 10)

- **Claims.** Share of onsets on beat positions.
- **Formula.** Notes (all tracks) with tick-in-bar % beat == 0 / all notes; beat = `ticksPerBeat(0)` = PPQ x 4 /
  denominator of bar 0 (`analysis.cpp:239`, `:369-381`; `time.cpp:73-76`).
- **Failure modes.** In 6/8 the beat is an eighth, so any eighth grid gives 1.0. The beat length comes from bar 0
  only. A sub-beat shift drives it to 0.
- **Planted cases.** MC-1: 64 eighths in 4/4: 32/64 = 0.5 (syncopation on the same fixture: (0 + 0.5 + 0.25 + 0.5 +
  0.25 + 0.5 + 0.25 + 0.5) / 8 = 0.34375). MC-2: the same 64 eighths in 6/8: 1.0. MC-3: MC-1 shifted by 120 ticks:
  0.0. MC-4: MC-1 with off-beat eighths moved to tick 320 within each beat (swing): 0.5.
- **Independent check.** Convergent: hand port. Divergent: oracle rhythm.lhl_syncopation on MC-1 and MC-2; report
  whether it treats 6/8 the same way.
- **Invalid if.** Product differs from the hand values. Construct: MC-2 shows the value is metre-notation dependent;
  cross-metre comparisons are invalid.
- **Owner and effort.** Engineering 1.5 h; research 0.25 h.

### 3.11 arrangement.role_separation (rank 11)

- **Claims.** Tracks sit in separate registers.
- **Formula.** Upper median pitch per pitched track (`p[n/2]` after nth_element); mean pairwise |difference| / 24,
  clamped; 1.0 with confidence 0.2 for one track (`analysis.cpp:430-434`).
- **Failure modes.** A single track scores the maximum. Saturates at a two-octave mean. Even note counts take the
  upper median.
- **Planted cases.** RS-1: three tracks of whole notes at 36, 60, 72: pairs 24, 36, 12, mean 24: 1.0. RS-2: two
  tracks at 60 and 64: 4/24 = 0.1667. RS-3: one track: 1.0. RS-4: track A notes 60 and 62, track B note 70: median A =
  62, |62 - 70| = 8: 0.3333 (a lower-median rule would give 0.4167). RS-5: bass 24 and lead 84: 60/24 clamped to 1.0.
- **Independent check.** Convergent: hand port.
- **Invalid if.** Product differs. Construct: RS-3 = RS-1 = RS-5 = 1.0 shows saturation and the single-track default.
- **Owner and effort.** Engineering 1 h; research 0.25 h.

### 3.12 longform.energy_arc_fit (rank 12)

- **Claims.** Section density follows planned section energy.
- **Formula.** (pearson(planned energy, onsets per bar per section) + 1) / 2; needs >= 3 sections
  (`analysis.cpp:447-460`). Pearson returns 0 when either side has no variance (`:134-141`), so the value is 0.5.
- **Failure modes.** Measures plan conformance, not energy heard. After SMF the planned energy is the default 0.5
  for every section (`include/midigenesis/core/score.h:73-74`), which yields 0.5 with confidence, not unknown. Drums
  count as density.
- **Planted cases.** One Lead track; three sections of 4 bars; quarters, eighths, sixteenths (4, 8, 16 onsets per bar).

  | Case | Planned energy | Expected |
  |---|---|---|
  | EA-1 | 0.2, 0.5, 0.8 | r = 3.6 / sqrt(0.18 x 74.6667) = 0.981981; value 0.990990 |
  | EA-2 | 0.5, 0.5, 0.5 | r = 0 by rule; value 0.5, confidence 0.5 |
  | EA-3 | 0.8, 0.5, 0.2 | value 0.009010 |
  | EA-4 | EA-1 via SMF (markers kept) | energy defaults to 0.5: value 0.5 |
- **Independent check.** Convergent: hand port. Divergent: oracle texture.density_arc on EA-1..EA-3 (it reads notes
  only, so it does not change between EA-1 and EA-3).
- **Invalid if.** Product differs. EA-2 and EA-4 returning a known 0.5 is a construct defect: "no plan" is scored as
  "half fit". It enters C_W at weight 2. Card and E59 report must name it.
- **Owner and effort.** Engineering 1.5 h; research 0.25 h.

### 3.13 harmony.cadence_strength and longform.final_resolution (rank 13)

- **Claims.** Sections end on a tonic-rooted chord; the song ends on the tonic.
- **Formula.** cadence_strength: chord-map chord at each section's last tick, root == key tonic, over sections
  (`analysis.cpp:297-308`). final_resolution: root of the last chord-map event == tonic, 1 or 0 (`:490`).
- **Failure modes.** Reads the chord map only, never the notes. Mode-blind (C minor counts in C major). The last map
  event may lie after the last note.
- **Planted cases.** CS-1: key C; sections bars 1-4 and 5-8; map C (bars 1-3), G (bar 4), F (bars 5-7), C (bar 8):
  cadence_strength 1/2 = 0.5, final_resolution 1. CS-2: bar 8 chord C minor {0,3,7}: unchanged (0.5, 1). CS-3: CS-1
  with bar 8 notes G3 B3 D4 F4 while the map says C: unchanged (0.5, 1). CS-4: map adds a C chord at bar 9 after the
  notes end on G in bar 8: final_resolution 1.
- **Independent check.** Divergent: seam.cadence_at_boundary and the theory reference `check_cadences` on CS-3's
  notes. They read the notes, so they should not report a tonic ending.
- **Invalid if.** Product differs. Construct: CS-3 shows both metrics describe the plan. In C_W they must be labelled
  plan conformance.
- **Owner and effort.** Engineering 1.5 h; research 0.25 h.

### 3.14 seam.cadence_at_boundary and the realised chord labeller (rank 14; E17, CS-1 named-chord check)

- **Claims.** Section ends close with an authentic or half cadence in the realised notes.
- **Formula.** Per interior boundary B: 1 if the realised-notes checker finds PAC, IAC or HC at the phrase end of the
  section ending at B; 0 for plagal, deceptive or none; unknown with the checker's not-applicable reason
  (`src/analysis/metric_seam.cpp:101-125`, `:131-160`, card `:359-360`). Classification `src/theory/harmony.cpp:99-112`.
  The key is the song-level notes-only key (3.1).
- **Failure modes.** One key per song: a local cadence in another key reads as none. HC counts the same as PAC. Any
  section ending on V counts, including a pre-chorus that leads into I. Not-applicable boundaries shrink the
  denominator.
- **Planted cases.** Key C major; two sections of 4 bars; boundary at tick 7680. Whole notes per bar. Bass (role Bass),
  Pad with three voices, Lead with one note. Bars 1-2: C (C3; E4 G4 C5; E5).

  | Case | Bar 3 | Bar 4 | Expected at the boundary |
  |---|---|---|---|
  | SC-PAC | G (G2; D4 G4 B4; D5) | C (C3; E4 G4 C5; C5) | PAC: 1 |
  | SC-IAC | as SC-PAC | C with Lead E5 | IAC: 1 |
  | SC-HC | D minor (D3; F4 A4 D5; F5) | G (G2; D4 G4 B4; D5) | HC: 1 |
  | SC-PL | F (F2; F4 A4 C5; C5) | C (C3; E4 G4 C5; C5) | plagal: 0 |
  | SC-DC | G as SC-PAC | A minor (A2; E4 A4 C5; C5) | deceptive: 0 |
  | SC-MOD | three sections; section 2 in E-flat ends B-flat to E-flat; sections 1 and 3 in C carry most of the note time | boundary 2: song key C, so bVII to bIII: 0 (a local reading says PAC) |

  If the checker returns not-applicable on any of these clean whole-note fixtures, that is itself a finding.
- **Independent check.** Convergent: theory reference `check_cadences` (MG-728 blind) on the same note lists, same
  subtype on every case. For CS-1: the named-chord scope check on bar 3 of SC-HC must say D minor in both product and
  `mg_oracle_theory`.
- **Invalid if.** Any subtype disagreement between product, reference and the table, except SC-MOD where the table
  states the song-key rule. Construct: SC-HC = SC-PAC = 1 shows the metric counts openness and closure alike; E17's
  report should give subtype counts beside the rate.
- **Owner and effort.** Engineering 3 h (five voices per fixture, two checkers); research 0.5 h.

### 3.15 Chord fit chord_tone_time (rank 15; E29)

- **Claims.** Share of a track's sounding time on chord tones.
- **Formula.** Per non-drum track: duration of notes whose pitch class is in the chord-map chord at the note's onset,
  or a planned tension above its root, / total duration (`metric_song.cpp:120-125`, `:135-147`, `:222-240`). The E29
  check passes at >= 0.5 (`include/midigenesis/analysis/brief_adherence.h:66`, uncalibrated;
  `autonomy_loop.cpp:261`).
- **Failure modes.** Circular with the engine's chord map. A note that crosses a chord change is judged only by its
  onset chord. A note before the first chord counts as a non-chord tone. The threshold is uncalibrated.
- **Planted cases.** Chord map C (bar 1), G (bar 2).

  | Case | Lead notes | Expected |
  |---|---|---|
  | CF-1 | E4 whole note bar 1; C4 half note and D4 half note in bar 2 | (1920 + 960) / 3840 = 0.75: pass |
  | CF-2 | one E4 from tick 960, 1920 ticks long (crosses into G) | 1.0 (onset chord C); a time-sliced reading gives 0.5 |
  | CF-3 | CF-1 notes with the map C, G replaced by A minor {9,0,4} in both bars | E4: yes; C4: yes; D4: no: (1920 + 960) / 3840 = 0.75 |
- **Independent check.** Convergent: hand port. Divergent: a time-sliced port (each tick judged by the chord sounding
  then) on CF-2.
- **Invalid if.** Product differs. Construct: CF-1 = CF-3 shows two different chord maps give the same fit; E29's
  chord-fit constraint measures note-map agreement.
- **Owner and effort.** Engineering 1.5 h; research 0.25 h.

### 3.16 Short cards (1-2 primaries each)

| Metric | Formula (file:line) | Planted case and hand value | Invalid if | Effort (eng) |
|---|---|---|---|---|
| melody.stepwise_ratio | steps (1-2 semitones) / non-zero intervals; 0.0 when all intervals are 0 (`analysis.cpp:322-331`) | 60 62 64 64 67 65: iv 2 2 0 3 -2: 3/4 = 0.75. Repeated note: 0.0 (not unknown). | product differs | 0.5 h |
| expression.velocity_range | (vel[n x 95/100] - vel[n x 5/100]) / 127 over sorted pitched velocities (`:525-529`) | 20 notes, velocities 40, 44, ..., 116: indices 1 and 19: (116 - 44)/127 = 0.5669. 19 notes at 80 plus one at 127: (127 - 80)/127 = 0.3701, so one accent moves it from 0 to 0.37. | product differs | 0.5 h |
| longform.theme_recurrence | sections holding the most-present tagged motif / sections; unknown without tags (`:469-486`) | 3 sections, motif tagged in sections 1 and 3: 2/3. SMF variant: unknown (tags lost). | product differs, or SMF variant not unknown | 0.5 h |
| rhythm.groove_consistency | mean Jaccard of sixteenth-grid onset sets of consecutive bars (`:393-407`) | MC-1 eighths: 1.0. Bar pattern {0,4,8,12} then {0,8}: 2/4 = 0.5. | product differs | 0.5 h |
| arrangement.section_contrast | min(1, CV of section onsets per bar) (`:445-455`) | EA-1 densities 4, 8, 16: population SD 4.9889, mean 9.3333: 0.5345. | product differs | 0.5 h |
| R6-007 tempo, metre, length, sections | tempo from `bpmAt(0)` within 0.5 BPM; metre of bar 0 exact; length within 1 bar; sections count and bars (`brief_adherence.cpp:700-783`) | A song at 120 BPM to bar 4 and 90 BPM after: tempo target 120 passes (only bar 0 read). 4/4 then 3/4 at bar 5: metre target 4/4 passes. | product differs from these readings; then the card must say "first tempo and first metre only" | 1 h |

## 4. Build order and totals

1. Key estimate (3.1) and the C_F set (3.2, 3.3, 3.5, 3.6, 3.7). They carry 8 + 4 + 2 + 2 + 2 + 2 primary
   dependencies and need no SMF work.
2. C_W (3.4) with its members 3.8-3.13 and the short cards. These need the SMF route.
3. Seam cadence and chord fit (3.14, 3.15), after the `mg_oracle_theory` port exists.
4. A baseline-metric oracle port: an independent recomputation of the 11 C_W metrics and the 3 C_F metrics that
   `tests/oracles/metric_family` lacks. Separate author, standard C++ only, same rule as that folder. Engineering
   6-8 h.

Totals: engineering about 27 h for sections 3.1-3.16 plus 6-8 h for the port; research about 6 h to review results and
update the metric cards. All 0 USD. CS-8 must finish before the 400 USD study scores outcomes (rev14 §2), so these
checks belong in Round 8 before P06.

Placement: Round 8 items under CS-8. No RC1 registered entry changes. Known code behaviours found here (3.1 failure
modes 1-2, the accent relation cell, the dead progressive_trance target, energy_arc_fit 0.5 on flat plans) go to
engineering as findings with these fixtures as acceptance tests. RC1 reports disclose them; they do not alter
registered analyses.

## 5. Top risks

1. **E09 and E11 rank by a four-metric "composite" made of the weakest metrics.** C_F is leap_recovery, gap_fill,
   chord_tone_ratio and accent_alignment. On constructed input a repeated single note scores 0.8333 and a varied
   melody 0.5625 (3.3). Three members are already gameable or failed (MG-287, X6). The fourth reads the engine's own
   chord map. It also shares the name "composite" with C_W, so readers may merge two different quantities.
2. **The realised-key verdict, used by 8 RC1 primaries and CS-1's scope check, passes C major on no evidence.**
   Empty or flat input returns the legacy C major key, so a C major target passes (3.1, K0 and K-flat). Modal targets
   ignore the tonic. Plain diatonic material reads as major (K2: C major 0.7564 over A minor 0.7121).
3. **C_W changes meaning across formats and rewards loops, with no independent port.** On the SMF route 8 of 18
   weight units go unknown and the rest renormalise. A struck chord scores 0.80 and an arpeggio loop 0.75 on
   constructed fixtures (3.4). Flat planned energy reads as a known 0.5, not unknown (3.12). A single track gets
   role_separation 1.0 (3.11). None of the 11 C_W metrics has an independent recomputation today.

Also noted: the E41 relation cell for accent_alignment under velocity x0.82 is wrong for any song with an on/off
velocity gap above 17.8 (3.5, A1).
