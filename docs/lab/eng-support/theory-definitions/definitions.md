# Theory definitions: research input for MG-725 (RP-183)

Status: research input, 2026-12-05. **Not the frozen spec.** Engineering (MG-725) owns the definitions spec
`docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`, its wording, its freeze and its hash. Every
choice below marked "recommendation, engineering decides" is a proposal. Sources and their access status are listed in
[README.md](README.md#sources); short source ids are used here (for example `[Huron2001]`).

Readers: MG-725 (definitions spec and fixture generator), MG-728 (reference checkers), MG-736 (key module), MG-742
(located voice-leading checkers), MG-753 (cadence checkers and notes-to-chord labeller).

## 0. Conventions used in this note

**Notation of worked examples.** 4/4 time. Bars and beats count from 1; beats are quarter notes (beat 3 is the third
quarter; 2.5 is the eighth after beat 2). Pitches are scientific pitch names with MIDI numbers, C4 = 60. Voices are S,
A, T, B (four-voice chorale texture) or U, L (two-voice: upper, lower); pop textures use M (melody), C1..Cn (chord
voices, numbered from the top) and Bs (bass). `R` is a rest. Durations are in beats. A tick position is
`(bar - 1) * 4 * PPQ + (beat - 1) * PPQ`; the JSON examples assume PPQ = 480.

**Voice.** A monophonic line: a track, or one voice of a track split by the fixture's construction. Voice order (the
"role order", highest first: S > A > T > B; U > L; M > C1 > ... > Cn > Bs) is fixed by construction, not recomputed from
pitch at each instant. Rules that speak of "upper" and "lower" voices use role order. (Convention: the cited sources
assume named parts; MIDI does not carry voice identity, so the generator must write it.)

**Notes, ties, rests.** A note is (voice, onset, duration, pitch). A tied continuation is merged into the preceding
note: it is not a new onset. Re-striking the same pitch is a new onset with zero melodic motion. A voice is *sounding*
at time t if one of its notes has onset <= t < onset + duration; otherwise it is resting at t.

**Pair transitions.** For voices i and j, let E(i, j) be the sorted set of onset times of either voice at which both
voices are sounding. A *pair transition* is a pair of consecutive elements t1 < t2 of E(i, j) such that neither voice
rests anywhere in [t1, t2) ("connected"). Each voice's melodic motion is d = p(t2) - p(t1) in semitones.

**Intervals.** The harmonic interval at t is `h = p_upper(t) - p_lower(t)` in semitones, with upper and lower by role
order; the size used for interval classes is `|h|`. Compound intervals reduce by `|h| mod 12`: class 7 is a perfect
fifth (P5, P12, P19 ...), class 0 is unison or octave (P1, P8, P15 ...). SMF carries no spelling, so a diminished sixth
(7 semitones) counts as a fifth and a diminished fifth (6) does not (convention; spelling-based definitions are not
implementable on SMF input).

**Motion classes** for a pair transition with melodic motions d_u (upper) and d_l (lower):
- static: d_u = 0 and d_l = 0;
- oblique: exactly one of d_u, d_l is 0;
- contrary: d_u and d_l are non-zero with opposite signs;
- similar: d_u and d_l are non-zero with the same sign;
- parallel: similar, and both harmonic intervals fall in the same interval class (for this note's rules: class 7 or
  class 0). The sources distinguish parallel (same interval) from similar (same direction) motion
  [Huron2001 D16-D17; OMT-1S "Intervals and motion"].

**Step and leap.** A step is a melodic motion of 1 or 2 semitones; 3 or more is a leap (convention: an augmented second,
3 semitones, counts as a leap because SMF cannot tell it from a minor third).

**Access status values** used in the README sources table: `open-full` (an open copy was read in full or in the cited
part), `open-secondary` (values or claims taken from a named open secondary source, the original not read),
`metadata-only` (bibliographic data and abstract verified; text not read). Profile values additionally carry a
verification status: `agreed-implementations` (identical in two or more independent open implementations) or `GAP`
(only one open source, or variants that disagree).

**Labels in fixtures** come from construction only (R6-176 Q1). A finding is identified by `rule_id`, location (bar,
beat, tick) and voices; hard negatives carry `hn.*` labels and the expectation `no finding for <rule_id>`.

---

## 1. `vl.parallel_fifths`: parallel fifths

**Definition.** For every pair of voices (all pairs, not only adjacent ones), a finding occurs at a pair transition
t1 -> t2 when (a) both harmonic intervals are in class 7, (b) both voices move (d_u != 0 and d_l != 0), and (c) they
move in the same direction. Compound fifths count (P5 -> P12 in the same direction is a finding). Location: t2, voices
(i, j). Oblique and static motion, contrary motion, and transitions broken by a rest in either voice are not findings.

**Sources.** [Huron2001] Part I "Parallel Unisons, Fifths and Octaves Rule" (no two voices should move in parallel
fifths) and the stricter "Consecutive Unisons, Fifths and Octaves Rule" (consecutive fifths, twelfths ... whether or not
the parts move in parallel); Part II D21. [OMT-1S] "Intervals and motion": two perfect consonances of the same size in
a row are forbidden, "P5–P12 is considered the same as P5–P5". [Hutchinson] 26.3 "Objectionable Parallels" (any two
voices, including twelfths).

**Disagreements.**
- *Parallel versus consecutive.* Huron reports that many theorists use the stricter consecutive rule, which also
  forbids fifths by contrary motion (P5 -> P12 contrary, P12 -> P5 contrary); OMT's first-species wording ("two perfect
  consonances of the same size in a row") reads the same way. Hutchinson and Huron's derived rule D21 speak of parallel
  motion. MG-725 lists contrary fifths and fifth-to-twelfth by contrary motion as hard negatives, so it has already
  chosen the parallel reading. **Recommendation, engineering decides:** `vl.parallel_fifths` = parallel only;
  optionally a separate `vl.consecutive_fifths_contrary` rule (severity info) so the stricter reading stays measurable
  without changing this rule's labels.
- *Across a rest.* The definition above breaks the transition at any rest. Huron's account rests on auditory images
  that "linger beyond the physical" sound (Part I, temporal continuity), which suggests a short rest does not remove the
  effect; no source read gives a duration threshold. **Recommendation, engineering decides:** any rest breaks the
  transition (simple, matches MG-725's hard negative "fifths across a rest"); record it as a convention.
- *Which voice pairs.* Huron and Hutchinson say "two voices"; in pop textures, chord voices of one block-chord track
  move in parallel by design (planing). **Recommendation, engineering decides:** check all pairs; report `track` per
  voice so a consumer can filter intra-track pairs; fixtures plant pop positives only in the melody-bass pair.
- *Unequal fifths* (P5 -> d5, d5 -> P5): not covered; class 6 is not class 7, so never a finding here.

**Worked example 1a (finding).** Two voices.

| bar | beat | voice | pitch | dur |
|---|---|---|---|---|
| 1 | 1 | U | D5 (74) | 2 |
| 1 | 1 | L | G4 (67) | 2 |
| 1 | 3 | U | E5 (76) | 2 |
| 1 | 3 | L | A4 (69) | 2 |

Intervals 7 -> 7, d_u = +2, d_l = +2: finding `vl.parallel_fifths` at bar 1 beat 3, voices (U, L), evidence
74/67 -> 76/69.

**Worked example 1b (finding, compound fifth).** U A4 (69) / L D4 (62) at 1:1 (7); U B5 (83) / L E4 (64) at 1:3 (19,
class 7). d_u = +14, d_l = +2, same direction, classes 7 -> 7: finding at 1:3, voices (U, L). (The same pitches with the
lower voice moving down, for example L D4 -> G3, would be contrary motion: see `hn.fifth_to_twelfth_contrary`.)

Hard negatives for this rule: `hn.contrary_fifths`, `hn.fifth_to_twelfth_contrary`, `hn.fifths_across_rest` (section
11).

---

## 2. `vl.parallel_octaves_unisons`: parallel octaves and unisons

**Definition.** As section 1 with interval class 0 instead of 7: at a pair transition, both harmonic intervals are in
class 0 (unison, octave, fifteenth ...), both voices move, in the same direction. Unison -> octave and octave ->
double octave in the same direction are findings. Location t2, voices (i, j). Static repetition of the same octave
(both voices re-strike or hold) is not a finding.

**Sources.** [Huron2001] Part I "Parallel Unisons, Fifths and Octaves Rule" and the consecutive variant; D6, D7
(unisons and octaves fuse most strongly, the basis of the prohibition); D21. [OMT-1S] "Intervals and motion".
[Hutchinson] 26.3 (parallel octaves and their octave equivalents, parallel unisons).

**Disagreements.**
- *Consecutive versus parallel*: as section 1. **Recommendation, engineering decides:** parallel only; optional
  `vl.consecutive_octaves_contrary` at severity info.
- *Doubling in pop textures.* A bass doubling the melody an octave or two below is idiomatic in popular music and is a
  parallel octave by this definition. No source read addresses popular textures. **Recommendation, engineering
  decides:** keep the definition style-neutral (finding), and let downstream reports group by texture.
- *Static octaves.* Huron's rule speaks of voices that "move" in parallel; with d = 0 for both voices there is no
  motion. All sources agree that held or re-struck octaves are not parallel motion (MG-725 hard negative
  `hn.static_doubled_octave`).

**Worked example 2a (finding).** U C5 (72) / L C4 (60) at 1:1, dur 2; U D5 (74) / L D4 (62) at 1:3, dur 2. Classes
0 -> 0, d_u = d_l = +2: finding at 1:3, voices (U, L).

**Worked example 2b (finding, unison to octave).** U E4 (64) / L E4 (64) at 1:1 (0); U G5 (79) / L G4 (67) at 1:3
(12, class 0). d_u = +15, d_l = +3, same direction: finding at 1:3.

---

## 3. `vl.hidden_outer`: hidden (direct, exposed) fifths and octaves in the outer voices

**Definition.** Only the outer-voice pair: the highest and the lowest voice in role order (S and B; U and L; M and Bs).
At a pair transition t1 -> t2 a finding occurs when (a) the motion is similar (both move, same direction), (b) the
interval at t2 is in class 0 (`subtype: octave`) or class 7 (`subtype: fifth`), (c) the interval at t1 is not in the same
class (otherwise it is a parallel, reported by sections 1-2, never twice), and (d) neither voice moves by step (both
leap). Location t2.

**Sources.** [Huron2001] Part I "Exposed (or Hidden or Direct) Octaves (and Fifths) Rule": approach by similar motion is
forbidden "unless at least one of the parts moves by diatonic step"; most theorists restrict it to octaves and to bass
and soprano. Part II D22 (same exception, derived from pitch proximity). [OMT-1S] "Intervals and motion": never move into
a perfect consonance by similar motion (no step exception stated).

**Disagreements.**
- *Exception.* Three readings: (A) no finding if at least one voice moves by step [Huron2001, canon and D22]; (B) no
  finding only if the upper voice moves by step (common textbook form; not stated in the open sources read, so not
  cited here); (C) no exception, any similar approach is a finding [OMT-1S]. **Recommendation, engineering decides:**
  (A), because MG-725 names Huron 2001 as the voice-leading source; record (B) as a parameter value
  `exception=upper_step` for the reference checker so the difference is measurable on fixtures (worked example 3b
  separates them).
- *Fifths included?* Huron: most theorists restrict to octaves, a minority add fifths. MG-725 names both.
  **Recommendation, engineering decides:** both, with `subtype` octave or fifth and severity warning for octaves, info
  for fifths.
- *Which pair.* Huron: most theorists restrict to bass and soprano; some apply it to every pair. MG-725 says outer
  voices. **Recommendation:** outer pair only (matches MG-725).

**Worked example 3a (finding, octave).** Four voices, C major.

| bar | beat | B | T | A | S |
|---|---|---|---|---|---|
| 1 | 1 | C3 (48) | G3 (55) | C4 (60) | E4 (64) |
| 1 | 3 | G3 (55) | B3 (59) | D4 (62) | G4 (67) |

S-B: 16 (class 4) -> 12 (class 0); d_S = +3 (leap), d_B = +7 (leap), similar: finding `vl.hidden_outer`, subtype
octave, at 1:3, voices (S, B). No other rule fires: T-B 7 -> 4, A-B 12 -> 7, S-A 4 -> 5, A-T 5 -> 3, S-T 9 -> 8; spacing
S-A 5, A-T 3.

**Worked example 3b (reading A: no finding; reading B: finding).**

| bar | beat | B | T | A | S |
|---|---|---|---|---|---|
| 1 | 1 | B2 (47) | G3 (55) | D4 (62) | G4 (67) |
| 1 | 3 | C3 (48) | G3 (55) | E4 (64) | C5 (72) |

S-B 20 (class 8) -> 24 (class 0), similar (+5, +1). The bass moves by step, so reading (A) gives no finding; reading (B)
(upper voice must step) gives a finding at 1:3. T holds (oblique to every voice).

---

## 4. `vl.voice_crossing`: voice crossing

**Definition (recommended).** For each pair of voices adjacent in role order (S-A, A-T, T-B; U-L; M-C1, C1-C2, ...,
Cn-Bs), at every onset time in E(i, j) compute h = p_upper - p_lower. The pair is *inverted* at that onset if h < 0
(strictly; a unison is not a crossing). A finding occurs for each maximal run of consecutive inverted elements of E(i, j)
whose length is at least 2 onsets; location = the first inverted onset; evidence = the run's start and end ticks and
pitches.

**Sources.** [Huron2001] Part I "Part-Crossing Rule" (parts should not cross with respect to pitch); D14; Part II notes
that in a study of part-crossing in Bach, practice was most consistent with the pitch-proximity principle. [OMT-1S]
"Independence of the lines": avoid voice crossing, the upper voice "temporarily lower" than the lower.

**Disagreements.**
- *Minimum length.* The sources forbid any crossing; none sets a duration. MG-725 lists "crossing for one onset only"
  as a hard negative, which is only a negative if the definition requires a persistence of more than one onset.
  **Recommendation, engineering decides:** require at least 2 consecutive inverted onsets (above), and mark the
  threshold as a convention in the frozen spec. If engineering prefers the strict reading (any inverted onset is a
  finding), the label of `hn.crossing_one_onset` must change to a positive (or a `subtype: momentary` info finding) and
  MG-725's hard-negative list must say so; the two choices cannot both hold.
- *Adjacent pairs only or all pairs.* A crossing of non-adjacent voices (S below T) implies at least one adjacent
  inversion unless voices are in unison; checking adjacent pairs is enough and avoids duplicates. **Recommendation:**
  adjacent pairs.
- *Overlap is a different rule.* Huron's "Part Overlap Rule" (D15) and OMT's "voice overlap" (a voice moving past the
  previous note of the neighbouring voice) are not crossings and are out of MG-725 scope; they must not be reported
  under `vl.voice_crossing`.

**Worked example 4a (finding).** Two voices, quarter notes.

| bar | beat | U | L |
|---|---|---|---|
| 1 | 1 | E4 (64) | C4 (60) |
| 1 | 2 | D4 (62) | F4 (65) |
| 1 | 3 | C4 (60) | G4 (67) |
| 1 | 4 | G4 (67) | E4 (64) |

Inverted at 1:2 and 1:3 (run length 2): finding `vl.voice_crossing` at 1:2, voices (U, L), run 1:2-1:3.

**Worked example 4b (one onset).** As 4a but at 1:3 U E4 (64), L C4 (60): inverted only at 1:2: no finding under the
recommended definition (`hn.crossing_one_onset`); a finding under the strict reading.

---

## 5. `vl.spacing_upper`: spacing wider than an octave between adjacent upper voices

**Definition.** For each pair of voices adjacent in role order among the *upper* voices, that is excluding every pair
that contains the lowest voice (S-A and A-T in four voices; M-C1, C1-C2, ... in pop textures; no pair in two-voice
textures), at every onset in E(i, j): a finding when |h| > 12 semitones. Exactly 12 is not a finding. One finding per
maximal run of consecutive over-wide onsets; location = first onset of the run.

**Sources.** [Huron2001] Part I "Chord Spacing Rule" (no more than an octave between soprano and alto, or alto and tenor;
no limit between tenor and bass); Part II D4-D5 derive a related, more general rule (wider intervals between lower
voices). [Hutchinson] 26.6 "Rules of Spacing" (same rule; more than an octave between S-A or A-T is a spacing error).

**Disagreements.**
- *Pop textures.* The sources speak of SATB. **Recommendation, engineering decides:** apply to the melody and chord
  voices (all non-bass voices, adjacent by role order); the bass is exempt as tenor-bass is in SATB.
- *Per onset or per chord.* **Recommendation:** per onset of E(i, j), grouped into runs (so a held wide chord gives one
  finding).
- *Crossed pairs.* If a pair is inverted, |h| is used; crossing is reported by section 4.

**Worked example 5a (finding).** B C3 (48), T G3 (55), A C4 (60), S E5 (76) at 1:1: S-A = 16 > 12: finding at 1:1,
voices (S, A). T-B = 7 and A-T = 5 are fine.

**Worked example 5b (exactly an octave).** B C3 (48), T G3 (55), A C4 (60), S C5 (72): S-A = 12: no finding
(`hn.spacing_exact_octave`). T-B 7.

**Worked example 5c (bass exempt).** B C2 (36), T G3 (55), A C4 (60), S E4 (64): T-B = 19: no finding.

---

## 6. `vl.range`: range against the instrument profile

**Definition.** Each voice is bound to an instrument profile with an inclusive range [low, high] in MIDI numbers. A
finding occurs for each note (onset; a tied continuation is the same note) with pitch < low or pitch > high; location =
note onset; evidence = pitch, low, high, `subtype` below or above.

**Sources.** [Huron2001] Part I "Registral Compass Rule": harmony is written between F2 and G5 (F2 = 41, G5 = 79).
[Hutchinson] 26.4 "Voice Ranges": SATB ranges based on Bach chorales; the values are given only in a figure, which was
not transcribed here (**gap**: no SATB range values are claimed from this source). The product's instrument profiles
(theory::checkInstrument, per the MG-742 scope) are engineering's own data and are not reviewed here.

**Disagreements.**
- *Absolute versus comfortable range.* Textbooks give classroom ranges narrower than what performers can play.
  **Recommendation, engineering decides:** the rule reads whatever [low, high] the profile declares; the frozen spec
  names which profile table the fixtures use and freezes it with the spec.
- *Fixture profiles.* **Recommendation:** fixtures use a small constructed profile table defined in the frozen spec
  (for example `fixture.upper = [60, 81]`, `fixture.lower = [41, 64]`), labelled a convention and not a claim about real
  instruments; one Huron-compass profile `fixture.compass = [41, 79]` cites [Huron2001].

**Worked example 6a.** Voice U bound to `fixture.upper = [60, 81]`: B5 (83) at 2:1: finding `vl.range` subtype above at
2:1; A5 (81) at 2:3: no finding (inclusive bound); B3 (59) at 3:1: finding subtype below.

---

## 7. `vl.unresolved_leading_tone`

**Definition.** Inputs: the key (tonic pitch class and mode) and the chord sequence with roman numerals; in fixtures
both come from construction labels; in the product they come from MG-736's notes_only key and MG-753's labeller or the
chord map. The *leading tone* is the pitch class one semitone below the tonic (in minor: the raised seventh degree). A
note is *active* if its pitch class is the leading tone and it sounds in a chord of dominant function (V, V7, vii°,
vii°7, viiø7). At the next chord whose function is not dominant (the "change of function"), the next note of the same
voice must be the tonic pitch a semitone above. A finding occurs (location = the leading-tone onset; evidence = the
leading tone, the next pitch of the voice, the two chords) when the next note is anything else, or the voice rests,
unless an exception applies:

- inner-voice exception: the voice is neither the highest nor the lowest in role order, and it moves down to the
  dominant pitch class (scale degree 5, a third below: 3 or 4 semitones) (`hn.inner_lt_descends`);
- the leading tone is held or repeated while the function stays dominant (no change of function yet: no check).

**Sources.** [OMT-TT] "Tendency tones": ti tends to be followed by do in the same voice, the resolution comes "upon
change of function"; exceptions: ti in a stepwise descent, ti in an inner voice moving down to sol ("frustrated
leading-tone"), ti as a dissonance of a tonic chord. [Hutchinson] 26.5 "Rules of Melody": scale degree 7 goes to 8;
27.3 V7 to I: "free" resolution, if 7 is not in the soprano it may move down a third to 5. [Huron2001] does **not**
cover tendency tones (its canon list omits them, and its scope note excludes several harmonic rules); it is not cited
for this rule.

**Disagreements.**
- *Which voices get the exception.* OMT: inner voice. Hutchinson: any voice but the soprano (which would include the
  bass). **Recommendation, engineering decides:** inner voices only (OMT), because a bass leading tone moving to 5 is a
  different progression (V6 -> I6/4 or similar) and outside the rule's intent.
- *Stepwise-descent exception* (OMT: ti may continue down in a line like re-do-ti-la-sol). **Recommendation,
  engineering decides:** exempt only when the leading tone is a passing note *not* in a dominant-function chord, which
  the "active" condition already excludes; no extra clause.
- *Deceptive progression* V -> vi: the change of function still requires ti -> do (Hutchinson 26.7 deceptive
  progression moves the third of V up by step). **Recommendation:** treated as any other change of function.
- *Resolution displaced to another octave or voice.* OMT requires the same voice. **Recommendation:** same voice,
  same octave region (+1 semitone only).
- *Where the key comes from.* A wrong key makes every check wrong. **Recommendation, engineering decides:** the rule
  takes the key as input and reports it in evidence; fixtures supply it by construction.

**Worked example 7a (resolved, no finding).** C major, V -> I.

| bar | beat | chord | B | T | A | S |
|---|---|---|---|---|---|---|
| 1 | 1 | V | G2 (43) | B3 (59) | D4 (62) | G4 (67) |
| 1 | 3 | I | C3 (48) | C4 (60) | E4 (64) | G4 (67) |

T: B3 -> C4 (+1): resolved. No finding.

**Worked example 7b (finding, soprano).**

| bar | beat | chord | B | T | A | S |
|---|---|---|---|---|---|---|
| 1 | 1 | V | G2 (43) | G3 (55) | D4 (62) | B4 (71) |
| 1 | 3 | I | C3 (48) | G3 (55) | E4 (64) | G4 (67) |

S: B4 -> G4 (-4) in the soprano: finding `vl.unresolved_leading_tone` at 1:1, voice S, evidence next pitch 67 at 1:3.
(S-B 28 -> 19 is contrary motion, not a parallel.)

**Worked example 7c (inner-voice exception).**

| bar | beat | chord | B | T | A | S |
|---|---|---|---|---|---|---|
| 1 | 1 | V | G2 (43) | D3 (50) | B3 (59) | G4 (67) |
| 1 | 3 | I | C3 (48) | E3 (52) | G3 (55) | E4 (64) |

A: B3 -> G3 (-4) in an inner voice: no finding (`hn.inner_lt_descends`). Checked: T-B 7 -> 4 (not parallel),
A-B 16 -> 7 contrary, S-B 24 -> 16, S-T 17 -> 12 contrary (inner pair), spacing S-A 8 and 9, A-T 9 and 3.

---

## 8. `vl.unresolved_seventh`: unresolved chordal seventh

**Definition.** Inputs as section 7 (key and chord labels). A note is a *chordal seventh* if its pitch class is the
seventh above the root of the sounding seventh chord. At the next chord in which that pitch class is not a chord tone,
the next note of the same voice must move down by step (1 or 2 semitones). A finding occurs (location = the seventh's
onset) when it moves otherwise or the voice rests. While the pitch class stays a chord tone (for example V7 -> V4/3) no
check is made; a seventh transferred to another voice within the same function is checked in the voice that holds it
at the change (OMT transfer rule).

**Sources.** [OMT-TT] "Functional dissonances": the seventh of every diatonic seventh chord is a functional dissonance;
it must be "resolved down by step in the same voice when the function changes"; it may be transferred to another
voice before resolution. [Hutchinson] 27.3: strict resolution of V7 -> I resolves 4 (the seventh) down; "improper"
resolutions in piano music are exceptions not accepted in exercises. [Huron2001] not applicable (does not cover
dissonance treatment).

**Disagreements.**
- *Trigger: change of function (OMT) or next chord without that pitch class.* These differ for chords of the same
  function that drop the seventh's pitch class (ii7 -> IV in some voicings). **Recommendation, engineering decides:**
  next chord without the pitch class (decidable from chord labels alone; function labels need an extra table).
- *Known textbook exceptions* (for example a seventh rising in a passing V4/3 between I and I6) are not described in
  the open sources read. **Recommendation:** no exception in the frozen spec; fixtures avoid that progression in
  positives and negatives alike, so the choice does not change any label.
- *Non-dominant sevenths* (ii7, IV7, viiø7): OMT applies the rule to every diatonic seventh chord. **Recommendation:** all
  seventh chords.

**Worked example 8a (resolved, no finding).** C major, V7 -> I.

| bar | beat | chord | B | T | A | S |
|---|---|---|---|---|---|---|
| 1 | 1 | V7 | G2 (43) | F3 (53) | B3 (59) | D4 (62) |
| 1 | 3 | I | C3 (48) | E3 (52) | C4 (60) | E4 (64) |

T: F3 -> E3 (-1): resolved; A: B3 -> C4 resolves the leading tone. No finding.

**Worked example 8b (finding).** As 8a but T F3 (53) -> G3 (55) at 1:3: finding `vl.unresolved_seventh` at 1:1, voice
T, evidence next pitch 55.

---

## 9. `cad.type`: cadence type at phrase ends

**Definition.** Inputs: the key, phrase-end positions, and for each phrase end the penultimate and final chord spans
(their roman numerals and, in the realised mode, the sounding bass and highest voice). **Phrase end** is a convention:
in fixtures it is written by construction (the last onset of a phrase, with the final chord lasting at least 2 beats);
in the product it comes from section or phrase boundaries (MG-753, MG-756). Classification, checked in this order
(major key; minor in brackets):

| cadence | penultimate | final | extra conditions |
|---|---|---|---|
| PAC | V or V7 | I (i) | both chords root position (bass = root); highest voice on the tonic at the final chord |
| IAC | V, V7, vii°, vii°7 | I (i) | any PAC condition not met; `iac_reason` lists which |
| DC | V or V7 | vi (VI) | - |
| PC | IV (iv) | I (i) | - |
| HC | any | V (root-position triad) | phrase ends on V |
| none | otherwise | | |

Minor keys: V means the major dominant (raised leading tone); a minor v -> i is `none` (subtype modal).

**Sources.** [Hutchinson] 7.4 "Cadences": authentic V–I, plagal IV–I, deceptive V–vi, half ending on V; 13.1 "The
Perfect Authentic Cadence": PAC requires V–I, both root position, tonic in the highest voice; otherwise (inversion,
tonic not on top, vii° in place of V) IAC. [OMT-Cad] "Authentic and half cadences": authentic = D5–T1 with sol to do in
the bass; IAC when the melody ends on mi (or sol); HC on V, almost always a root-position triad. [Huron2001] not
applicable.

**Disagreements.**
- *IAC with inverted chords or vii°.* Hutchinson counts them as IAC; OMT defines authentic cadences by the bass
  motion sol -> do, so inverted dominants are not authentic cadences at all. **Recommendation, engineering decides:**
  Hutchinson (broader, decidable), with `iac_reason` (inversion, soprano_not_tonic, leading_tone_chord) so the OMT
  reading can be recovered by filtering.
- *Deceptive cadence breadth.* Hutchinson notes "V to not-I" as a broader description. **Recommendation:** DC only
  for V(7) -> vi (VI); other V departures are `none` with `subtype: v_departure`.
- *HC with V7 or inverted V.* OMT: almost always a root-position triad. **Recommendation:** HC = root-position V triad;
  V7 or inverted V at a phrase end is `none` with `subtype: hc_variant`.
- *Plagal cadence position.* No source read requires root position. **Recommendation:** no position condition.
- *Cadential six-four* (I6/4 V I) [OMT-Cad compound cadences]: the I6/4 is part of the dominant; the penultimate span is
  the V. **Recommendation:** the labeller treats a I6/4 directly before V over the same bass as dominant; fixtures may
  avoid it in the test split to keep labels unambiguous.

**Worked example 9a (PAC).** C major, phrase end at 2:1 (final chord 4 beats).

| bar | beat | chord | B | T | A | S |
|---|---|---|---|---|---|---|
| 1 | 3 | V | G2 (43) | B3 (59) | D4 (62) | D5 (74) |
| 2 | 1 | I | C3 (48) | C4 (60) | E4 (64) | C5 (72) |

Root position both, soprano C5 = tonic: PAC at 2:1. (Checked: S-B 31 -> 24 contrary; S-A 12 -> 8; no parallels.)

**Worked example 9b (IAC).** Worked example 7a as a phrase end at 1:3: V -> I root position, soprano G4 (scale degree
5): IAC, `iac_reason: soprano_not_tonic`.

**Worked example 9c (HC).**

| bar | beat | chord | B | T | A | S |
|---|---|---|---|---|---|---|
| 1 | 3 | I | C3 (48) | G3 (55) | E4 (64) | C5 (72) |
| 2 | 1 | V | G2 (43) | G3 (55) | D4 (62) | B4 (71) |

Phrase ends on root-position V: HC at 2:1.

**Worked example 9d (PC).**

| bar | beat | chord | B | T | A | S |
|---|---|---|---|---|---|---|
| 1 | 3 | IV | F2 (41) | A3 (57) | C4 (60) | F4 (65) |
| 2 | 1 | I | C3 (48) | G3 (55) | C4 (60) | E4 (64) |

PC at 2:1. (A-B 19 -> 12 with A held: oblique.)

**Worked example 9e (DC).**

| bar | beat | chord | B | T | A | S |
|---|---|---|---|---|---|---|
| 1 | 3 | V | G2 (43) | D3 (50) | B3 (59) | G4 (67) |
| 2 | 1 | vi | A2 (45) | C3 (48) | C4 (60) | E4 (64) |

DC at 2:1 (doubled third in vi, as in Hutchinson 26.7). Checked: T-B 7 -> 3 contrary; S-B 24 -> 19 contrary.

---

## 10. `key.estimate`: key-finding procedure

**Definition.** Given a passage (all voices, or a selected subset such as melody only), build a 12-element pitch-class
vector, compare it with each of the 24 rotated key profiles of one profile set by the chosen matching function, and
return the best key with its score, the runner-up, the margin and tie flags (10.3, 10.4). The profile set, matching
function, input weighting and any product deviations (MG-736: `bass_weight`, `final_root_boost`) are parameters
recorded in every result.

**Sources.** [KK1982] (metadata-only), [Temperley1999] (metadata and abstract), [AS2013] (metadata and abstract);
values from open implementations [music21], [Essentia], [partitura], [justkeydding]; procedure descriptions from
[partitura] and [Yust]. See 10.1-10.3 for which claim rests on which source.

**Disagreements.** (a) Matching by correlation (KK, Temperley) versus Euclidean distance (AS); (b) duration input
versus segment presence (Temperley 1999); (c) the label "temperley" names different profiles in different libraries;
(d) two unexplained Albrecht-Shanahan variants. Recommendations, engineering decides, are given in 10.1, 10.3 and 10.4.

**Worked example.** The C major scale C4 D4 E4 F4 G4 A4 B4 in quarter notes followed by C5 held 2 beats gives the
duration vector (C=3, D=1, E=1, F=1, G=1, A=1, B=1, others 0). With `kk` and Pearson correlation the best key is C major
(r = 0.9061), runner-up A minor (0.7142), margin 0.1919; more cases in 10.4.

### 10.1 Profiles

Index 0 is the tonic, then ascending semitones (for C: C, C#, D, Eb, E, F, F#, G, Ab, A, Bb, B). Keys are obtained by
rotating the profile to each of 12 tonics, giving 24 candidate keys.

| profile | mode | values | where the values were read | status |
|---|---|---|---|---|
| Krumhansl-Kessler 1982 (`kk`) | major | 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 | [music21], [Essentia], [partitura] (cites Krumhansl 1990 p. 30) | agreed-implementations; 1982 table not read |
| Krumhansl-Kessler 1982 (`kk`) | minor | 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 | same | agreed-implementations; 1982 table not read |
| Temperley 1999 (`temperley`) | major | 5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0 | [Essentia] (attributed to Temperley 1999); [partitura] (same values, labelled "CBMS", citing Temperley 2007 Table 6.1) | agreed-implementations; 1999 table not read |
| Temperley 1999 (`temperley`) | minor | 5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0 | same | agreed-implementations; 1999 table not read |
| Albrecht-Shanahan 2013 (`as`) | major | variant 1: 0.238, 0.006, 0.111, 0.006, 0.137, 0.094, 0.016, 0.214, 0.009, 0.080, 0.008, 0.081 | [justkeydding] `albrecht_shanahan1` only | **GAP** |
| Albrecht-Shanahan 2013 (`as`) | minor | variant 1: 0.220, 0.006, 0.104, 0.123, 0.019, 0.103, 0.012, 0.214, 0.062, 0.022, 0.061, 0.052 | [justkeydding] `albrecht_shanahan1` only | **GAP** |

**GAP, Albrecht-Shanahan.** Only one open implementation holds these values, and it holds two variants:
`albrecht_shanahan1` (above, three decimals, consistent in form with a printed table) and `albrecht_shanahan2`
(different values to six significant digits, for example major tonic 0.21169). Neither the repository nor its
companion paper [Napoles2019] says which is the published table; that paper reports different accuracies for the two
(its Table of global key-finding results). The 2013 paper was not read (closed access). **MG-736 must verify the values
against the paper before entering them; until then MG-725 should not freeze any fixture label that depends on `as`
values** (the recommended labels below depend on construction, not on any profile, so this gap does not block MG-725).

**Pitfall: the name "temperley".** music21's `TemperleyKostkaPayne` (identifiers include `temperley`) and justkeydding's
`temperley` are the Kostka-Payne corpus profile of Temperley 2007 (major tonic 0.748), not the 1999 profile above.
partitura's Kostka-Payne minor profile also differs from music21's in one value (index 1: 0.048 versus 0.084). The frozen
spec should name profiles by work and year and list the 24 values, never by a library's identifier.

### 10.2 What each profile was derived from

- **KK 1982:** probe-tone ratings by listeners after key-defining contexts [Yust, section 2; KK1982 title and
  metadata]. A perceptual rating profile, not a count of notes.
- **Temperley 1999:** the abstract says alternative values are proposed for the profiles and tested on Bach's fugue
  subjects (Well-Tempered Clavier) and excerpts from the Kostka-Payne harmony textbook [Temperley1999 abstract]. Yust
  groups Temperley's 2001 distributions with those created "by hand" to optimise key-finding [Yust, section 2]; the
  1999 paper's own account of how the numbers were chosen was not read (gap).
- **AS 2013:** trained on 490 pieces encoded in Humdrum kern with known keys, tested on 492 others [AS2013 abstract].

### 10.3 Matching procedure

- **Correlation (Krumhansl-Schmuckler).** Input vector x: total duration of each pitch class over the passage (ties
  merged, rests ignored). For each of the 24 keys, compute the Pearson correlation r(x, rotated profile). The estimate is
  the key with the largest r [partitura key_identification.py implements this with duration-summed pitch classes and a Pearson correlation;
  Yust section 3 describes correlation as the usual method]. The original Krumhansl 1990 description was not read.
- **Temperley 1999 changes** [Temperley1999 abstract]: a "somewhat simplified" matching formula, segment-wise
  presence/absence input instead of summed durations, and a modulation penalty between segments. The exact formula was
  not read (gap). For MG-736, these are procedure options separate from the profile values.
- **Euclidean distance (Albrecht-Shanahan).** The abstract states the algorithm uses Euclidean distance rather than
  correlation. Yust: both distributions normalised to sum 1, distance over the 12 pitch classes; the estimate is the
  key with the smallest distance.

**Recommendation, engineering decides:** MG-736 separates `profile = kk | temperley | as` from `match = pearson |
euclidean` and `input = duration | presence`; defaults `pearson` and `duration` for kk and temperley (as shipped), and
`euclidean` for `as` only if engineering wants the published AS procedure. Every result records all three choices
plus `bass_weight` and `final_root_boost` (MG-736 scope).

### 10.4 Ties, undefined inputs, ambiguity

Computed with the values above (throwaway script `out/rp183/keycalc.py`, not committed; durations in beats):

| input (pitch-class durations) | kk best (r) | temperley best (r) | as variant 1, euclidean best (d) |
|---|---|---|---|
| C major scale C4..C5 in quarters, final C held 2 beats | C major 0.9061; A minor 0.7142 | C major 0.8618; F major 0.6065 | C major 0.1516; F major 0.2258 |
| A natural minor scale A..A, final A 2 beats | A minor 0.8796; A major 0.5950 | A minor 0.6490; **C major 0.6065 = F major 0.6065** | A minor 0.1798; D minor 0.2095 |
| white keys, equal durations | C major 0.7564; A minor 0.7121 | C major 0.9365; F major 0.6502 | C major 0.1606; A minor 0.1776 |
| pentatonic C D E G A, equal | C major 0.7557; G major 0.7169 | C major 0.7098; G major 0.6383 | C major 0.2093; A minor 0.2316 |
| all 12 pitch classes, equal | undefined (zero variance) | undefined | all keys of one mode at equal distance |

Consequences for the definitions spec:
- **Exact ties occur** (Temperley profile, A minor scale: second place tied). **Recommendation, engineering decides:**
  scores are compared after rounding to 1e-9; tied keys are all reported; the reported key is chosen by a fixed order
  (lowest tonic pitch class, then major before minor) and the result carries `tied: true`.
- **Undefined input.** A flat distribution (or an empty passage) has zero variance: correlation is undefined. The
  estimator must return `key: null, reason: "flat_distribution"` (or `"empty"`), never a key.
- **Ambiguity margin.** Report `margin = score(best) - score(second)` (for distance, second minus best). Whether a margin
  counts as ambiguous is a threshold no source read provides. **Recommendation:** report the margin; fixture labels for
  ambiguous classes are sets of acceptable keys (fixture-cases.md K5, K6), not a margin threshold.
- **Relative and parallel confusions.** Relative keys (C major, A minor) share all seven pitch classes, so with no tonic
  emphasis the scores are close (white keys: kk 0.7564 versus 0.7121). Parallel keys (C major, C minor) differ in scale
  degrees 3, 6 and 7, so passages that omit them (open fifths, pentatonic subsets) confuse mode. Reported tendencies
  (secondary, via the music21 docstrings quoting the Humdrum keycor manual): the KK profile has a tendency to pick the
  dominant key, the Temperley-Kostka-Payne profile to pick the relative major for minor pieces. Yust (section 3)
  argues correlation is biased towards the major mode, consistent with the AS finding that distance does better on
  minor pieces [AS2013 abstract].

---

## 11. Hard negatives (MG-725 list)

Each case is a near miss: it looks like a finding of the named rule but is not one under the recommended definitions.
Expected label: `no finding for <rule_id>`, plus the `hn.*` label for bookkeeping.

| label | rule | construction (two voices unless stated) | why not a finding |
|---|---|---|---|
| `hn.contrary_fifths` | vl.parallel_fifths | U D5 (74) / L G3 (55) at 1:1 (19, P12); U A4 (69) / L D4 (62) at 1:3 (7, P5) | d_U = -5, d_L = +7: contrary motion (parallel reading). A finding only under the consecutive reading. |
| `hn.fifths_across_rest` | vl.parallel_fifths | U D5 (74) 1:1 dur 2; L G4 (67) 1:1 dur 1; L rests 1:2; U E5 (76) / L A4 (69) at 1:3 | L rests in [1:1, 1:3): the transition is not connected. Convention. |
| `hn.fifth_to_twelfth_contrary` | vl.parallel_fifths | U G4 (67) / L C4 (60) at 1:1 (7); U D5 (74) / L G3 (55) at 1:3 (19) | d_U = +7, d_L = -5: contrary; classes 7 -> 7 by compound reduction but not parallel. |
| `hn.static_doubled_octave` | vl.parallel_octaves_unisons | U C5 (72) / L C4 (60) at 1:1 dur 2; both re-strike C5 / C4 at 1:3 | d = 0 for both: static motion. |
| `hn.inner_lt_descends` | vl.unresolved_leading_tone | worked example 7c (four voices, A: B3 -> G3 over V -> I) | inner-voice exception (OMT frustrated leading tone). |
| `hn.crossing_one_onset` | vl.voice_crossing | worked example 4b (inverted at 1:2 only) | run length 1 < 2 (recommended convention; a finding under the strict reading, see section 4). |
| `hn.spacing_exact_octave` | vl.spacing_upper | worked example 5b (S-A = 12) | the rule needs more than 12 semitones. |

Additional near misses worth planting (proposals, not in MG-725's list): oblique fifths (one voice holds, `vl.parallel_fifths`);
P5 -> d5 (class 7 -> 6); hidden octave approached with a step in one voice (worked example 3b, reading A); unison
between adjacent voices (not a crossing); tenor-bass over an octave (spacing, bass exempt); seventh held into the next
chord of the same function (no check yet).

---

## 12. Located-finding JSON shape (proposal)

A proposal for the shared schema MG-725 freezes and MG-728, MG-742, MG-753 and MG-736 emit. Field names are
suggestions; engineering owns the final schema.

Voice-leading finding:

```json
{
  "schema": "mg.theory.finding/0-proposal",
  "rule_id": "vl.parallel_fifths",
  "subtype": null,
  "definitions_sha256": "<sha256 of the frozen definitions spec>",
  "track": [1, 2],
  "voices": ["U", "L"],
  "bar": 1,
  "beat": 3.0,
  "tick": 960,
  "severity": "warning",
  "evidence": {
    "from": {"tick": 0, "pitches": [74, 67]},
    "to": {"tick": 960, "pitches": [76, 69]},
    "intervals_semitones": [7, 7],
    "motion": "parallel"
  },
  "label_source": "checker"
}
```

Cadence finding (two modes reported separately, per MG-753):

```json
{
  "schema": "mg.theory.finding/0-proposal",
  "rule_id": "cad.type",
  "subtype": "PAC",
  "definitions_sha256": "<sha256 of the frozen definitions spec>",
  "track": [1, 2, 3, 4],
  "voices": ["S", "B"],
  "bar": 2,
  "beat": 1.0,
  "tick": 1920,
  "severity": "info",
  "evidence": {
    "mode": "realised_notes",
    "key": {"tonic_pc": 0, "mode": "major"},
    "penultimate": "V",
    "final": "I",
    "bass": [43, 48],
    "highest": [74, 72],
    "iac_reason": []
  },
  "label_source": "checker"
}
```

Key estimate:

```json
{
  "schema": "mg.theory.finding/0-proposal",
  "rule_id": "key.estimate",
  "subtype": null,
  "definitions_sha256": "<sha256 of the frozen definitions spec>",
  "track": null,
  "voices": [],
  "bar": 1,
  "beat": 1.0,
  "tick": 0,
  "severity": "info",
  "evidence": {
    "profile": "kk",
    "match": "pearson",
    "input": "duration",
    "bass_weight": 1.0,
    "final_root_boost": null,
    "key": {"tonic_pc": 0, "mode": "major"},
    "score": 0.9061,
    "runner_up": {"tonic_pc": 9, "mode": "minor", "score": 0.7142},
    "margin": 0.1919,
    "tied": false,
    "reason": null
  },
  "label_source": "checker"
}
```

A fixture label uses the same shape with `"label_source": "construction"` and an added `"construction"` object holding
the generator parameters (fixture-cases.md), so a checker finding and a label compare field by field on `rule_id`,
`subtype`, `voices`, `tick`.
