# Proposed constructed fixture cases for MG-725 (RP-183)

Status: research proposal, 2026-12-05. Engineering's seeded generator (MG-725) is the source of truth for seeds, counts,
splits and files; this document proposes what to construct and how to label it. Rule ids, notation and hard-negative
labels are those of [definitions.md](definitions.md). All proposals are marked "recommendation, engineering decides"
where a choice is involved.

## 1. Construction principles

1. **No source music.** Every passage is fully determined by the parameters listed in its case: texture, key,
   scale-degree pattern or seeded walk, rhythm template, progression template, voicing rule, transposition and seed. A
   reviewer can rebuild any passage from its label without any existing piece. Progression templates are generic
   roman-numeral sequences (for example I-IV-V-I), not transcriptions.
2. **Background then plant.** The generator first builds a clean background passage, then splices one planted
   instance (positive or hard negative) at a chosen bar, beat and voice pair, then re-checks the whole passage with an
   exhaustive brute-force implementation of every rule of the definitions spec (R6-176 Q3). If any unplanted instance
   appears, the passage is discarded and the seed advanced; the number of rejected seeds is recorded per passage.
3. **Labels from construction only** (R6-176 Q1): the label is written by the plant operation, including its
   parameters, never read back from a checker.
4. **Formats** (R6-176 Q4): SMF plus plain JSON note list for every passage; MGL where expressible; the label JSON beside
   each.
5. **Splits** by seed: development and test splits drawn from disjoint seed ranges of the 20261203 family; the test
   split holds at least 200 positives and 200 hard negatives per rule (MG-725 acceptance).

### Shared building blocks (proposal)

| block | values |
|---|---|
| textures | `two_voice` (U, L); `chorale` (S, A, T, B); `pop` (M, C1-C3 block chords, Bs) |
| keys | 24: 12 tonics x {major, minor (harmonic minor for V)} |
| rhythm templates | `r4q` four quarters; `r2h` two halves; `rhqq` half + two quarters; `r8e` eight eighths (melody only); `rdq` dotted quarter + eighth + half |
| progression templates | `p_auth` I-IV-V-I; `p_circ` I-vi-ii-V; `p_pop` I-V-vi-IV; `p_min` i-iv-V-i; `p_plag` I-IV-I |
| melody walk | seeded walk on scale degrees, steps in {-2, -1, +1, +2} degrees with weights (0.2, 0.3, 0.3, 0.2), leaps of a third or fourth with probability 0.15, start on degree 1, 3 or 5, end on degree 1 (clear classes) |
| voicing rule | chord tones assigned nearest to the previous chord, root doubled in root position, upper voices within the fixture profiles, spacing at most an octave between adjacent upper voices (background only) |
| fixture range profiles | `fixture.upper = [60, 81]`, `fixture.middle = [53, 74]`, `fixture.lower = [41, 64]`, `fixture.compass = [41, 79]` (conventions, the last after Huron's registral compass) |

Counts (proposal): each rule case below x 12 transpositions x 3 textures where meaningful x seeds until the quota is
reached; with 4 positive and 4 negative case templates per rule this gives 48 x seeds per texture, so about 5 seeds per
template and texture reach 200 per class in the test split.

## 2. Per-rule cases

Plant positions: bar 2 or 3 of a 4-bar background, beat 1 or 3, so that the planted transition never touches the first
or last onset of the passage.

### `vl.parallel_fifths`

| case | texture | construction | label |
|---|---|---|---|
| pf.pos.step | all | voice pair (i, j) at interval 7 at t1; both move by the same step (+-1 or +-2) keeping 7 | positive at t2, voices (i, j) |
| pf.pos.leap | all | as above, both move by the same leap (3-5 semitones) | positive |
| pf.pos.compound | two_voice, chorale | 7 -> 19 or 19 -> 7 with both voices in the same direction | positive |
| pf.pos.pop_mb | pop | melody and bass a twelfth apart moving in parallel | positive, voices (M, Bs) |
| pf.neg.contrary | all | 19 -> 7 by contrary motion | `hn.contrary_fifths` |
| pf.neg.rest | all | 7 at t1, one voice rests for 1 beat, 7 at t2 in the same direction | `hn.fifths_across_rest` |
| pf.neg.f2t | all | 7 -> 19 by contrary motion | `hn.fifth_to_twelfth_contrary` |
| pf.neg.oblique | all | a fifth approached by oblique motion (one voice holds, the other moves into class 7) | `hn.other` (near miss) |
| pf.neg.unequal | all | P5 -> d5 (7 -> 6), both voices moving in the same direction | `hn.other` (unequal fifths, class 6 is not class 7) |

### `vl.parallel_octaves_unisons`

| case | texture | construction | label |
|---|---|---|---|
| po.pos.octave | all | 12 -> 12 both voices same step | positive |
| po.pos.unison_octave | two_voice, chorale (inner pair) | 0 -> 12 same direction | positive |
| po.pos.double | two_voice | 12 -> 24 same direction | positive |
| po.pos.pop_double | pop | bass doubles melody 2 octaves below for two onsets | positive, voices (M, Bs) |
| po.neg.static | all | 12 held or re-struck in both voices | `hn.static_doubled_octave` |
| po.neg.contrary | all | 12 -> 24 by contrary motion | `hn.other` (consecutive, not parallel) |
| po.neg.rest | all | 12 -> 12 same direction with a rest in one voice | `hn.other` |

### `vl.hidden_outer`

| case | texture | construction | label |
|---|---|---|---|
| ho.pos.octave | chorale, pop, two_voice | outer pair, non-0 class -> class 0, similar motion, both voices leap | positive, subtype octave |
| ho.pos.fifth | chorale, pop, two_voice | non-7 class -> class 7, similar motion, both leap | positive, subtype fifth |
| ho.neg.upper_step | chorale | similar into class 0 with the upper voice moving by step | `hn.other` (no finding under readings A and B) |
| ho.neg.lower_step | chorale | similar into class 0, lower voice steps, upper leaps (worked example 3b) | `hn.other` under reading A; label carries `reading_dependent: "upper_step"` |
| ho.neg.inner | chorale | same planted motion in an inner pair (A, B) | `hn.other` (not the outer pair) |

### `vl.voice_crossing`

| case | texture | construction | label |
|---|---|---|---|
| vc.pos.two | two_voice, chorale (adjacent pair) | adjacent pair inverted for 2 consecutive onsets of E(i, j) | positive at first inverted onset |
| vc.pos.long | chorale | inverted for 3-4 onsets | positive |
| vc.neg.one | two_voice, chorale | inverted for exactly 1 onset | `hn.crossing_one_onset` (label carries `reading_dependent: "strict"`) |
| vc.neg.unison | two_voice, chorale | adjacent voices meet in unison for 2 onsets | `hn.other` (unison is not crossing) |
| vc.neg.overlap | chorale | lower voice moves above the previous pitch of the upper voice without inverting at any onset | `hn.other` (overlap, not crossing) |

### `vl.spacing_upper`

| case | texture | construction | label |
|---|---|---|---|
| sp.pos.sa | chorale | S-A = 13-16 semitones for 1 onset | positive |
| sp.pos.at | chorale | A-T = 13-16 for 2 onsets (one run) | positive, one finding |
| sp.pos.pop | pop | M-C1 = 13-19 | positive |
| sp.neg.exact | chorale, pop | adjacent upper pair exactly 12 | `hn.spacing_exact_octave` |
| sp.neg.bass | chorale | T-B = 15-24 | `hn.other` (bass pair exempt) |

### `vl.range`

| case | texture | construction | label |
|---|---|---|---|
| rg.pos.above | all | one note 1-3 semitones above the voice's fixture profile high bound | positive, subtype above |
| rg.pos.below | all | one note 1-3 semitones below the low bound | positive, subtype below |
| rg.neg.bound | all | one note exactly on the low or high bound | `hn.other` (inclusive bounds) |
| rg.neg.tie | all | an in-range note tied across a bar line (one onset) | `hn.other` |

### `vl.unresolved_leading_tone`

| case | texture | construction | label |
|---|---|---|---|
| lt.pos.soprano | chorale, pop (M) | leading tone in the highest voice over V, next note not the tonic (down 1-4 or up 2) at I | positive at the leading-tone onset |
| lt.pos.inner_up2 | chorale | inner-voice leading tone moves up 2 at I | positive |
| lt.pos.rest | chorale | leading-tone voice rests at the change of function | positive |
| lt.neg.inner | chorale | inner-voice leading tone moves down to scale degree 5 at I (worked example 7c) | `hn.inner_lt_descends` |
| lt.neg.held | chorale | leading tone held across V -> V7 (no change of function) then resolves | `hn.other` |
| lt.neg.passing | two_voice | leading tone as a passing note over a non-dominant chord | `hn.other` |

### `vl.unresolved_seventh`

| case | texture | construction | label |
|---|---|---|---|
| s7.pos.up | chorale | V7 -> I with the seventh moving up 2 | positive at the seventh's onset |
| s7.pos.leap | chorale | ii7 -> V with the seventh leaping away | positive |
| s7.neg.held | chorale | V7 -> V4/3 (seventh stays a chord tone), then resolves down | `hn.other` |
| s7.neg.resolved | chorale | seventh moves down 1 or 2 | `hn.other` (clean control) |

Seventh-chord cases avoid the passing V4/3 between I and I6 (definitions.md section 8).

### `cad.type`

| case | texture | construction | label |
|---|---|---|---|
| cd.pac | chorale, pop | ... V - I, both root position, highest voice 2 -> 1 or 7 -> 1, final chord >= 2 beats at a constructed phrase end | `cad.type` PAC |
| cd.iac.sop | chorale, pop | as PAC with highest voice ending on 3 or 5 | IAC, `iac_reason: soprano_not_tonic` |
| cd.iac.inv | chorale | V6 - I or V - I6 | IAC, `iac_reason: inversion` |
| cd.hc | chorale, pop | phrase ends on root-position V triad | HC |
| cd.pc | chorale, pop | IV - I (iv - i in minor) | PC |
| cd.dc | chorale, pop | V - vi (V - VI in minor) | DC |
| cd.neg.v7end | chorale | phrase ends on V7 | `none`, subtype `hc_variant` (near miss for HC) |
| cd.neg.midphrase | chorale | V - I in the middle of a phrase (no phrase end) | no cadence finding |

Phrase ends are written by construction (phrase length 4 bars, final chord on beat 1 of bar 4 or 5, held at least 2
beats). Cadence fixtures carry both the realised notes and a chord map that agrees with them; the contradiction cases
below test the two modes against each other.

## 3. Key passages

**Grid.** 24 keys x 6 classes x 3 lengths (2, 4, 8 bars) = 432 cells; 10 seeded variants per cell = 4,320 passages
(MG-725 acceptance). Where a class has no natural major/minor split, its 24 "keys" are defined below so every class
still has 24 cells per length.

| class | id | 24 cells | construction | expected label |
|---|---|---|---|---|
| clear diatonic | K1 | 12 tonics x {major, minor} | pop or chorale texture; progression `p_auth` (major) or `p_min` (minor), repeated to length; melody walk ending on degree 1; final chord tonic, held 2 beats | the constructed key |
| melody only | K2 | 12 x {major, minor} | single voice, melody walk with rhythm `r4q` or `rhqq`, starting and ending on degree 1, every scale degree present at least once in 4- and 8-bar passages (2-bar passages: at least 5 degrees including 1, 3, 5) | the constructed key |
| bass and chords only | K3 | 12 x {major, minor} | no melody; block chords from `p_auth` / `p_min` or `p_circ` plus a root bass; final tonic | the constructed key |
| modal | K4 | 12 tonics x {Dorian, Mixolydian} | melody walk and chords drawn only from the mode's pitch set, tonic emphasised (start, end, longest note, final chord on the modal tonic); Dorian uses i-IV-i, Mixolydian I-bVII-I | `{tonic_pc, mode: dorian or mixolydian}`; for a major/minor estimator the label lists the acceptable answers: Dorian -> {tonic minor, the major key sharing its pitch set (a whole tone below)}, Mixolydian -> {tonic major, major key a fourth above} (recommendation, engineering decides) |
| relative-pair ambiguous | K5 | 12 relative pairs x {major-weighted start, minor-weighted start} | pitch set of the shared diatonic collection only, equal total duration on the two tonics, no cadence, no raised leading tone; the variant tag says which tonic opens the passage | the set {relative major, relative minor}; any other key is wrong |
| chromatic and pentatonic controls | K6 | 12 pentatonic transpositions + 12 chromatic passages | pentatonic: the 5 pitch classes of the major pentatonic on each tonic, equal durations, no tonic emphasis; chromatic: all 12 pitch classes with equal total duration, starting on each pitch class | pentatonic: the set of 6 keys whose diatonic collection contains all 5 pitch classes (see note); chromatic: `key: null` with `reason: flat_distribution` |

Note on K6 pentatonic: the major pentatonic on C (C D E G A) is contained in the diatonic collections of C major, G major
and F major and their relative minors (A, E, D minor). **Recommendation, engineering decides:** label = that set of 6
keys, and score the estimator on "answer within the set", since construction cannot single out one key.

Note on K6 chromatic: a correlation-based estimator receives a zero-variance input; the definitions spec should state
the expected output (`key: null`, definitions.md 10.4). A product estimator with `bass_weight` or `final_root_boost`
may break the flatness; the label is defined on the notes_only mode with weight 1.0.

Lengths: 2 bars = 8 quarter beats, 4 bars = 16, 8 bars = 32; templates repeat or extend to length; the final bar of
K1-K4 ends on the tonic.

## 4. Contradiction cases

Chord map in a different key than the notes (MG-725; used by MG-736 to show that notes_only ignores the chord map and
by MG-753 to separate its realised and declared modes).

| case | construction | expected label |
|---|---|---|
| contradiction.step | notes of a K1 passage in key X; chord map of the same harmonic rhythm transposed to X + 2 semitones | notes_only key = X; declared-chord key = X + 2; cadence realised mode follows the notes |
| contradiction.relative | notes in X major; chord map in the relative minor (vi as i) | notes_only = X major |
| contradiction.parallel | notes in X major; chord map in X minor | notes_only = X major |
| contradiction.fifth | notes in X; chord map in the dominant key | notes_only = X |

Proposal: 24 keys x 4 cases x 3 lengths x 2 variants = 576 passages, outside the 4,320 key passages.

## 5. Label JSON (proposal)

Ticks assume PPQ 480 (proposal).

Each passage gets one label file listing every planted instance in the shape of definitions.md section 12, with
`"label_source": "construction"` and the construction parameters, for example:

```json
{
  "schema": "mg.theory.fixture_label/0-proposal",
  "passage_id": "pf.pos.step-chorale-T05-s000123",
  "split": "test",
  "seed": 20261203000123,
  "texture": "chorale",
  "key": {"tonic_pc": 5, "mode": "major"},
  "length_bars": 4,
  "construction": {
    "background": {"progression": "p_auth", "rhythm": "r2h", "voicing": "nearest", "rejected_seeds": 3},
    "plant": {"case": "pf.pos.step", "bar": 2, "beat": 3.0, "voices": ["A", "B"], "motion_semitones": [2, 2]}
  },
  "expected": [
    {"rule_id": "vl.parallel_fifths", "subtype": null, "voices": ["A", "B"], "bar": 2, "beat": 3.0, "tick": 2880,
     "label_source": "construction"}
  ],
  "expected_absent": ["vl.parallel_octaves_unisons", "vl.hidden_outer", "vl.voice_crossing", "vl.spacing_upper",
                      "vl.range", "vl.unresolved_leading_tone", "vl.unresolved_seventh"],
  "derived_from_existing_piece": false
}
```

A hard-negative label lists the `hn.*` label and an empty `expected` for its rule:

```json
{
  "schema": "mg.theory.fixture_label/0-proposal",
  "passage_id": "sp.neg.exact-chorale-T00-s000045",
  "split": "dev",
  "seed": 20261203000045,
  "texture": "chorale",
  "key": {"tonic_pc": 0, "mode": "major"},
  "length_bars": 4,
  "construction": {
    "background": {"progression": "p_auth", "rhythm": "r2h", "voicing": "nearest", "rejected_seeds": 0},
    "plant": {"case": "sp.neg.exact", "bar": 3, "beat": 1.0, "voices": ["S", "A"], "interval_semitones": 12}
  },
  "hard_negative": "hn.spacing_exact_octave",
  "expected": [],
  "expected_absent": ["vl.spacing_upper"],
  "derived_from_existing_piece": false
}
```

## 6. Hard-negative label index

| label | rule | cases |
|---|---|---|
| `hn.contrary_fifths` | vl.parallel_fifths | pf.neg.contrary |
| `hn.fifths_across_rest` | vl.parallel_fifths | pf.neg.rest |
| `hn.fifth_to_twelfth_contrary` | vl.parallel_fifths | pf.neg.f2t |
| `hn.static_doubled_octave` | vl.parallel_octaves_unisons | po.neg.static |
| `hn.inner_lt_descends` | vl.unresolved_leading_tone | lt.neg.inner |
| `hn.crossing_one_onset` | vl.voice_crossing | vc.neg.one |
| `hn.spacing_exact_octave` | vl.spacing_upper | sp.neg.exact |
| `hn.other` | any | additional near misses, each with a `near_miss` string (proposal) |

MG-725 requires at least 200 hard negatives per rule. Four rules (vl.hidden_outer, vl.range, vl.unresolved_seventh,
cad.type) have no hard negative in MG-725's named list; the `hn.other` cases above fill their quotas
(recommendation, engineering decides).
