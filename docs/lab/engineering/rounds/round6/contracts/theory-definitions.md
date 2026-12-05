# Theory definitions (frozen): rules, key procedure and located-finding JSON

Feature MG-725 (R6-176). Status: **frozen**. The sha256 of this file's exact bytes is recorded in
`tests/r6/theory/fixtures/manifest.json` (`definitions.sha256`); CTest `governance.r6_theory_definitions_frozen` fails
when it changes. A later feature never edits this file: a different definition is a new file with a new rule id or
version, recorded through its own MG id. Readers: MG-725 fixture generator, MG-728 reference checkers, MG-736 key
module, MG-742 located voice-leading checkers, MG-753 cadence checkers, experiments E51 and E52.

Literature basis: the cited works below, with the access status recorded by the research input RP-183
(`docs/lab/eng-support/theory-definitions/`, which also holds the longer discussion of each disagreement). Anything
the cited works do not fix is stated as a **convention**; the seven readings the sources leave open are decided by the
reversible lead decisions D1-D7 (section 14). Quotes are 15 words or fewer. The research red team of 2026-12-05
(blind, before the freeze) was folded in; the items it raised that are deferred are listed in section 16.

## 1. Sources

| id | work | access |
|---|---|---|
| [Huron2001] | Huron, D. (2001). Tone and voice: A derivation of the rules of voice-leading from perceptual principles. *Music Perception* 19(1), 1-64. doi:10.1525/mp.2001.19.1.1 | read in full (author-posted HTML, archived copy) |
| [KK1982] | Krumhansl, C. L., & Kessler, E. J. (1982). Tracing the dynamic changes in perceived tonal organization in a spatial representation of musical keys. *Psychological Review* 89(4), 334-368. doi:10.1037/0033-295X.89.4.334 | metadata only; values from open implementations |
| [Temperley1999] | Temperley, D. (1999). What's key for key? The Krumhansl-Schmuckler key-finding algorithm reconsidered. *Music Perception* 17(1), 65-100. doi:10.2307/40285812 | metadata and abstract only; values from open implementations |
| [AS2013] | Albrecht, J., & Shanahan, D. (2013). The use of large corpora to train a new type of key-finding algorithm: An improved treatment of the minor mode. *Music Perception* 31(1), 59-67. doi:10.1525/mp.2013.31.1.59 | metadata and abstract only; values **unverified** (section 12.1) |
| [OMT-1S] | Shaffer, K., Hughes, B., & Moseley, B. *Open Music Theory* (v1), "Composing a first-species counterpoint" | read (CC BY-SA 4.0) |
| [OMT-TT] | Same, "Tendency tones and functional harmonic dissonances" | read (CC BY-SA 4.0) |
| [OMT-Cad] | Same, "Classical cadence types" | read (CC BY-SA 4.0) |
| [Hutchinson] | Hutchinson, R. *Music Theory for the 21st-Century Classroom* (musictheory.pugetsound.edu/mt21c) | read (GNU FDL) |
| [OpenImpl] | Open implementations whose profile tables were read: music21 `analysis/discrete.py`; Essentia `tonal/key.cpp`; partitura `utils/globals.py`, `musicanalysis/key_identification.py`; justkeydding `keyprofile.cc` | values read, no code copied |

Huron 2001 does not cover tendency tones, dissonance treatment or cadences; those rules cite [OMT-TT], [OMT-Cad] and
[Hutchinson] only.

## 2. Shared conventions

**Time.** 4/4, PPQ 480, so a bar is 1920 ticks and a beat (quarter) 480. Bars and beats count from 1:
`tick = (bar - 1) * 1920 + (beat - 1) * 480`; beat 2.5 is the eighth after beat 2. Bar and beat are metric positions
counted from tick 0, not score bar numbers; pickups and other meters are out of scope of this file.

**Input scope (convention).** The input is quantised and legato: onsets and ends lie on the grid the passage uses and
a line has no articulation gaps. Exact ticks are compared, so a 10-tick gap is a rest (D5) and attacks 5 ticks apart
are different onsets. Performed or humanised MIDI must be quantised by a declared, versioned preprocessing step before
these definitions apply (MG-742 scope; see section 16).

**Voices and role order (convention).** A voice is a monophonic line, one track. Its role order (highest first) is
fixed by the passage, never recomputed from pitch: two-voice U > L; chorale S > A > T > B; pop M > C1 > C2 > C3 > Bs.
"Upper" and "lower" in a pair, "highest" and "lowest" voice, and "adjacent" pairs follow role order. The *outer pair*
is the highest and the lowest voice. (The cited works assume named parts; MIDI carries no voice identity, so the
passage states it.)

**Notes.** A note is (voice, onset tick, duration, pitch); MIDI numbers, C4 = 60. A tie is one note (one onset).
Re-striking the same pitch is a new onset with zero melodic motion. A voice *sounds* at t if one of its notes has
onset <= t < onset + duration, else it *rests* at t.

**Pair onsets and pair transitions.** For voices i (upper) and j (lower), E(i, j) is the sorted set of onset times of
either voice at which both voices sound. A *pair transition* is two consecutive elements t1 < t2 of E(i, j) such that
neither voice rests anywhere in [t1, t2) (decision D5: any rest breaks the transition). Melodic motion
d = p(t2) - p(t1) per voice, in semitones.

**Intervals.** h(t) = p_upper(t) - p_lower(t). Interval class c = |h| mod 12: class 7 is a fifth (P5, P12, P19, ...),
class 0 a unison or octave (P1, P8, P15, ...). SMF carries no spelling, so classes are by semitones (convention).

**Motion of a pair transition** with motions d_u, d_l: *static* both 0; *oblique* exactly one 0; *contrary* both
non-zero with opposite signs; *similar* both non-zero with the same sign; *parallel* similar with the same interval
class at t1 and t2 [Huron2001 Part II D16-D17; OMT-1S "Intervals and motion"].

**Step and leap.** A step is |d| of 1 or 2 semitones; |d| >= 3 is a leap (convention: an augmented second counts as a
leap; SMF cannot tell it from a minor third).

**Chord map.** An optional list of chord spans (tick, duration, roman, root pitch class, pitch classes, seventh pitch
class or none). Roman vocabulary, relative to the key: major I, ii, iii, IV, V, vi, viio, V7, ii7, viio7, viih7; minor i,
iio, III, iv, V, VI, viio, V7, iih7, viio7 (`o` diminished, `h` half-diminished; the minor V is the major dominant of
harmonic minor). *Dominant function*: V, V7, viio, viio7, viih7. A span's chord is the chord sounding during it.
A span whose roman is outside this vocabulary (applied chords such as V/V, borrowed chords such as bVII) is `unknown`,
and so is a gap in the chord map; a boundary or phrase end that touches an unknown span is not checked and is reported
as `not_applicable` with reason `unknown_chord`. Before any check, consecutive spans with the same roman and the same
pitch classes are merged into one span (its onset is the first one's). A cadential six-four is labelled by its
sounding chord (I with the fifth in the bass), not as V. The *bass* of a span is the lowest voice's pitch at the span's
onset (none when that voice rests there).

**Key input.** The leading-tone, seventh and cadence rules take the key (tonic pitch class, mode) as an input; in the
fixtures it comes from construction, in the product from the key module (MG-736) or a declared key. Every finding of
these rules reports the key used in its evidence.

**Phrase ends (convention).** A list of ticks, each the onset of a phrase's final chord span; supplied by construction
in the fixtures (final chord at least 2 beats long) and by section or phrase boundaries in the product.

**Range profiles.** Each voice is bound to a profile [low, high] (inclusive, MIDI numbers). The fixture profiles are
conventions, not claims about real instruments: `fixture.upper` [60, 81], `fixture.middle` [53, 74],
`fixture.low_middle` [48, 69], `fixture.lower` [36, 64], and `fixture.compass` [41, 79] after Huron's registral
compass (F2 to G5) [Huron2001 Part I, Registral Compass Rule]. No SATB range values are taken from any source
(the [Hutchinson] 26.4 range figure was not transcribed). Worked examples bind voices to `example.open` [0, 127]
unless stated.

## 3. `vl.parallel_fifths`: parallel fifths

**Definition.** For every pair of voices (all pairs, not only adjacent), a finding at each pair transition t1 -> t2
whose motion is parallel with interval class 7 at both t1 and t2 (both voices move, same direction; compound fifths
count), except an *octave shift*: both motions are whole octaves (d_u and d_l both multiples of 12), a restatement of
the same fifth in another register, which is not a finding. Intervals use |h|, so a crossed pair is checked like any
other (example 3c). Location t2; voices (upper, lower); severity warning; evidence the pitches at t1 and t2, the two intervals and
the motion. Static, oblique and contrary motion and transitions broken by a rest are not findings (D4, D5). Class 6
(a diminished fifth) is never a fifth here, so a diminished fifth to a perfect fifth (6 -> 7) in similar motion is
out of scope of this rule (section 16).

**Sources.** [Huron2001] Part I "Parallel Unisons, Fifths and Octaves Rule" and Part II D21; [OMT-1S] "Intervals and
motion" (a fifth followed by a twelfth counts as the same interval); [Hutchinson] 26.3 "Objectionable Parallels"
(any two voices, compound intervals included).

**Decisions.** D4 parallel only (Huron's stricter consecutive rule, which also forbids contrary fifths, is not this
rule; contrary cases are hard negatives tagged `consecutive`). D5 rests break the transition. All pairs are checked;
`tracks` lets a consumer filter pairs inside one block-chord track.

**Worked example 3a (finding).** Two voices. U D5 (74) and L G4 (67) at 1:1, 2 beats; U E5 (76) and L A4 (69) at
1:3, 2 beats. Classes 7 -> 7, d_u = +2, d_l = +2: finding at bar 1 beat 3 (tick 960), voices (U, L).

**Worked example 3b (finding, compound).** U A4 (69) / L D4 (62) at 1:1; U B5 (83) / L E4 (64) at 1:3 (19 semitones,
class 7). d_u = +14, d_l = +2: parallel, finding at 1:3. With U A4 (69) -> E5 (76) and L D4 (62) -> A3 (57) instead,
the interval goes 7 -> 19 (class 7) by contrary motion (d_u = +7, d_l = -5): no finding
(`hn.fifth_to_twelfth_contrary`).

**Worked example 3c (finding, crossed pair).** U G4 (67) / L C4 (60) at 1:1 (h = +7); U A4 (69) / L E5 (76) at 1:3
(h = -7, |h| = 7). d_u = +2, d_l = +16, similar: parallel fifths, finding at 1:3, voices (U, L) (`pf.crossed`). A checker
that keeps the sign of h or takes a negative remainder misses it. The pair is inverted at one onset only, so no
crossing finding (D1).

**Worked example 3d (no finding, octave shift).** U D5 (74) / L G4 (67) at 1:1; U D6 (86) / L G5 (79) at 1:3. Both move
+12: an octave shift, no finding (`hn.octave_shift_fifth`).

## 4. `vl.parallel_octaves_unisons`: parallel octaves and unisons

**Definition.** As section 3 with interval class 0 (unison, octave, double octave, ...) at both t1 and t2, both voices
moving in the same direction, with the same octave-shift exception (both motions whole octaves: no finding). Unison -> octave and octave -> double octave in the same direction are findings. Held or
re-struck octaves (static motion) are not. Location t2; voices (upper, lower); severity warning.

**Sources.** [Huron2001] Part I "Parallel Unisons, Fifths and Octaves Rule", Part II D6-D7 (tonal fusion of unisons
and octaves) and D21; [OMT-1S] "Intervals and motion"; [Hutchinson] 26.3.

**Decisions.** D4 and D5 as section 3. The rule is style-neutral: a pop bass doubling the melody in octaves is a
finding; reports may group by texture.

**Worked example 4a (finding).** U C5 (72) / L C4 (60) at 1:1, 2 beats; U D5 (74) / L D4 (62) at 1:3. Classes 0 -> 0,
d = +2 both: finding at 1:3, voices (U, L).

**Worked example 4b (finding, unison to octave).** U E4 (64) / L E4 (64) at 1:1; U G5 (79) / L G4 (67) at 1:3
(12, class 0); d_u = +15, d_l = +3: finding at 1:3.

## 5. `vl.hidden_outer`: hidden (direct) fifths and octaves in the outer voices

**Definition.** Only the outer pair. A finding at a pair transition t1 -> t2 when (a) the motion is similar, (b) the
class at t2 is 0 (`subtype: octave`, severity warning) or 7 (`subtype: fifth`, severity info), (c) the class at t1 is
not the class at t2 (a same-class approach is a parallel, sections 3-4, never reported twice), and (d) neither voice
moves by step (decision D2). Location t2; voices (highest, lowest).

**Sources.** [Huron2001] Part I "Exposed (or Hidden or Direct) Octaves (and Fifths) Rule": similar approach is
forbidden "unless at least one of the parts moves by diatonic step"; most theorists restrict it to the outer parts;
Part II D22. [OMT-1S] "Intervals and motion" states the rule without the step exception.

**Decisions.** D2: at least one voice stepping exempts (Huron). Under the alternative "the upper voice must step",
a case where only the lower voice steps would be a finding; such fixtures carry `reading_dependent: "upper_step"`,
and result summaries report the number of `upper_step` cases so the stricter reading can be recomputed.

**Worked example 5a (finding, octave).** Chorale, no chord map.

| tick (bar:beat) | B | T | A | S |
|---|---|---|---|---|
| 0 (1:1) | C3 (48) | G3 (55) | C4 (60) | E4 (64) |
| 960 (1:3) | G3 (55) | B3 (59) | D4 (62) | G4 (67) |

S-B 16 (class 4) -> 12 (class 0), d_S = +3 and d_B = +7 (both leaps), similar: finding `vl.hidden_outer`, subtype
octave, at 1:3, voices (S, B). No other finding: A-B 12 -> 7 and S-T 9 -> 8 are not the outer pair; no parallel
(T-B 7 -> 4, A-T 5 -> 3, S-A 4 -> 5); spacing S-A 4 and 5, A-T 5 and 3.

**Worked example 5b (no finding under D2).**

| tick | B | T | A | S |
|---|---|---|---|---|
| 0 (1:1) | B2 (47) | G3 (55) | D4 (62) | G4 (67) |
| 960 (1:3) | C3 (48) | G3 (55) | E4 (64) | C5 (72) |

S-B 20 (class 8) -> 24 (class 0), similar (+5, +1): the bass steps, so no finding (`hn.hidden_lower_step`,
`reading_dependent: "upper_step"`). T holds.

## 6. `vl.voice_crossing`: voice crossing

**Definition.** For each pair adjacent in role order, at each element t of E(i, j) the pair is *inverted* if
h(t) < 0 (a unison is not a crossing). A finding for each maximal run of consecutive inverted elements of E(i, j) of
length >= 2 (decision D1). Location the first inverted onset; voices (upper, lower); severity warning; evidence the
run's first and last tick and the pitches there.

**Sources.** [Huron2001] Part I "Part-Crossing Rule" and D14; [OMT-1S] "Independence of the lines" (avoid voice
crossing).

**Decisions.** D1 (convention): a crossing must persist for at least 2 consecutive onsets of the pair; one inverted
onset is not a finding (`hn.crossing_one_onset`, `reading_dependent: "strict"`). Voice overlap (Huron's Part Overlap
Rule, D15) is a different rule and never reported here. Only adjacent pairs are checked. Runs are over the elements
of E(i, j): a time when either voice rests is not an element, so a rest does not end a run (unlike D5 for
transitions), and a unison element (not inverted) ends it. D1 counts onsets, so it depends on articulation (a crossed
whole note is one onset, re-struck crossed quarters are four); a time-based persistence reading is deferred
(section 16).

**Worked example 6a (finding).** Two voices, quarter notes: (U, L) = (E4 64, C4 60) at 1:1, (D4 62, F4 65) at 1:2,
(C4 60, G4 67) at 1:3, (G4 67, E4 64) at 1:4. Inverted at 1:2 and 1:3: finding at 1:2 (tick 480), voices (U, L), run
480-960. No other finding (every transition is contrary).

**Worked example 6b (one onset, no finding).** As 6a but at 1:3 (E4 64, C4 60): inverted only at 1:2, run length 1.

## 7. `vl.spacing_upper`: spacing wider than an octave between adjacent upper voices

**Definition.** For each pair adjacent in role order that does not contain the lowest voice (S-A, A-T; M-C1, C1-C2,
C2-C3; none in two-voice passages), at each element of E(i, j): over-wide if |h| > 12. One finding per maximal run of
consecutive over-wide elements; location the run's first onset; voices (upper, lower); severity warning. Exactly 12 is
not a finding.

**Sources.** [Huron2001] Part I "Chord Spacing Rule" (no more than an octave between soprano and alto or alto and
tenor; tenor-bass unrestricted), Part II D4-D5; [Hutchinson] 26.6 "Rules of Spacing".

**Decisions.** Convention: pop chord and melody voices are treated as the upper voices, the bass exempt as in SATB.
No cited work states a spacing limit between a melody and an accompaniment pad, so pop findings on the M-C1 pair are a
convention only; reports keep them apart from chorale findings, and a voice-separation step for polyphonic pad tracks
is required before product use (section 16). A crossed pair uses |h|.

**Worked example 7a (finding).** B C3 (48), T G3 (55), A C4 (60), S E5 (76) at 1:1: S-A 16 > 12: finding at 1:1,
voices (S, A).

**Worked example 7b (no finding).** B C3 (48), T G3 (55), A C4 (60), S C5 (72): S-A exactly 12
(`hn.spacing_exact_octave`). **Worked example 7c (no finding).** B C2 (36), T G3 (55), A C4 (60), S E4 (64): T-B 19,
the bass pair is exempt (`hn.spacing_bass_pair`).

## 8. `vl.range`: range against the instrument profile

**Definition.** For each note whose pitch is below its voice's profile low (`subtype: below`) or above its high
(`subtype: above`): a finding at the note onset; voices (that voice); severity warning; evidence pitch, low, high.
Bounds are inclusive.

**Sources.** [Huron2001] Part I "Registral Compass Rule" (harmony between F2 and G5); [Hutchinson] 26.4 "Voice Ranges"
(the values are in a figure not transcribed: no values claimed).

**Decisions.** Convention: the rule reads whatever profile the passage binds; the fixture profiles are listed in
section 2.

**Worked example 8a.** Voice U bound to `fixture.upper` [60, 81]: B5 (83) at 2:1 is a finding subtype above at 2:1
(tick 1920); A5 (81) at 2:3 is not (inclusive bound, `hn.range_on_bound`); B3 (59) at 3:1 is a finding subtype below
at 3:1 (tick 3840).

## 9. `vl.unresolved_leading_tone`

**Definition.** Inputs: key and chord map (no chord map: not applicable). The leading tone LT is the pitch class one
semitone below the tonic (in minor the raised seventh degree). At every boundary tc between two known chord spans where
the span ending at tc, [ta, tc), has dominant function and the span starting at tc does not (a *change of function*),
for each voice:

1. n is the voice's last note with onset in [ta, tc) (n may be held across tc). If there is none, or n's pitch class is
   not LT, nothing is checked.
2. If the voice rests at any time in [tc, tc + 480] before a note of a pitch other than n.pitch begins, the line ends:
   no finding.
3. Otherwise the *resolution* r is the voice's first note with onset in [tc, tc + 480] whose pitch differs from
   n.pitch. The leading tone is resolved when r.pitch = n.pitch + 1 (a retardation that resolves within the beat is
   resolved).
4. *Inner-voice exception*: no finding when the voice is neither the highest nor the lowest in role order, the span
   starting at tc is I (i), and r.pitch = n.pitch - 4 (scale degree 5).
5. Otherwise (r is another pitch, or the pitch does not change within the beat) a finding: location n's onset; voices
   (that voice); severity warning; evidence the leading tone, the resolution pitch or none, the two chords and the key.

While the function stays dominant (V -> V7) nothing is checked; the check happens at the change. An LT in a span
without dominant function is never checked.

**Sources.** [OMT-TT] "Tendency tones": the leading tone tends to the tonic in the same voice upon change of function;
exception for an inner voice moving down to the fifth degree ("frustrated leading tone"). [Hutchinson] 26.5 "Rules of
Melody" (scale degree 7 goes to 8) and 27.3 (V7 to I: if 7 is not in the soprano it may move down to 5).
[Huron2001] does not cover this rule and is not cited for it.

**Decisions.** Conventions: the exception applies to inner voices only (OMT), not to the bass, and only into I (i),
where degree 5 is a chord tone (Hutchinson 27.3 states it for V7 to I); a deceptive V -> vi needs 7 -> 8 in every
voice. Same voice, +1 semitone only. The resolution window of one beat and the line-ends reading of a rest are
conventions (no cited work fixes them).

**Worked example 9a (resolved).** C major, chord map V (1:1, 2 beats), I (1:3, 2 beats).

| tick | chord | B | T | A | S |
|---|---|---|---|---|---|
| 0 (1:1) | V | G2 (43) | B3 (59) | D4 (62) | G4 (67) |
| 960 (1:3) | I | C3 (48) | C4 (60) | E4 (64) | G4 (67) |

T B3 -> C4: resolved, no finding.

**Worked example 9b (finding).** As 9a but S B4 (71) -> G4 (67), T G3 (55) held, A D4 (62) -> E4 (64), B G2 (43) ->
C3 (48): the soprano leading tone does not resolve: finding at 1:1 (tick 0), voice S.

**Worked example 9c (inner-voice exception).** V: B G2 (43), T D3 (50), A B3 (59), S G4 (67); I: B C3 (48),
T E3 (52), A G3 (55), S E4 (64). A B3 -> G3 (-4) in an inner voice: no finding (`hn.inner_lt_descends`).

**Worked example 9d (retardation, resolved).** As 9a but T B3 (59) held from 1:1 to 1:4 (3 beats), then C4 (60) at
1:4 for 1 beat: r is C4 at 1:4 = tc + 480, inside the window: no finding.

**Worked example 9e (line ends).** As 9b but S B4 (71) for 2 beats, then a rest for 2 beats: the soprano rests at tc,
the line ends: no finding (`hn.lt_line_ends`).

**Worked example 9f (no exception into vi).** C major, V (1:1) -> vi (1:3): B G2 (43) -> A2 (45), T D3 (50) ->
C3 (48), A B3 (59) -> G3 (55), S G4 (67) -> E4 (64). The alto leaves the leading tone down a major third, but the new
chord is vi, not I: finding at 1:1, voice A. The fixtures plant the same move into iii (III), where degree 5 is a
chord tone (`lt.inner_down_not_i`).

## 10. `vl.unresolved_seventh`: unresolved chordal seventh

**Definition.** Inputs: key and chord map. At every boundary tc between two known chord spans where the span ending at
tc, [ta, tc), is a seventh chord with seventh pitch class s and the span starting at tc does not contain s, for each
voice: n is the voice's last note with onset in [ta, tc). If n's pitch class is s, steps 2 and 3 of section 9 apply
(a rest within the beat ends the line: no finding; r is the first different pitch with onset in [tc, tc + 480]). The
seventh is resolved when r.pitch is n.pitch - 1 or n.pitch - 2 (down by step). *Rising-seventh exception*: no finding
when the ending span is V7 with scale degree 2 in the bass (V4/3), the starting span is I (i) with scale degree 3 in the
bass (I6), and r rises by step to scale degree 5. Otherwise (another pitch, or no change within the beat) a finding at
n's onset; voices (that voice); severity warning; evidence the seventh, the resolution pitch or none, the two chords.
While s stays in the next chord (V7 -> V7 in another inversion) nothing is checked; a seventh passed to another voice
is checked in the voice that holds it at the change.

**Sources.** [OMT-TT] "Functional dissonances": the seventh of a diatonic seventh chord resolves down by step in the
same voice when the function changes, and may be transferred to another voice before. [Hutchinson] 27.3 (V7 to I,
the seventh resolves down). [Huron2001] not applicable.

**Decisions.** Conventions: the trigger is the next chord without s (decidable from chord labels alone), every
seventh chord type; the only exception is the passing V4/3 -> I6 rising seventh (red-team finding 12; the standard
textbook exception), with the one-beat window and line-ends reading of section 9.

**Worked example 10a (resolved).** C major, V7 (1:1) -> I (1:3): B G2 (43) -> C3 (48), T F3 (53) -> E3 (52),
A B3 (59) -> C4 (60), S D4 (62) -> E4 (64). T resolves the seventh down, A the leading tone up: no finding.

**Worked example 10b (finding).** As 10a but T F3 (53) -> G3 (55): finding `vl.unresolved_seventh` at 1:1 (tick 0),
voice T.

**Worked example 10c (rising seventh, no finding).** C major, V7 with D in the bass (1:1) -> I with E in the bass
(1:3): B D3 (50) -> E3 (52), T G3 (55) -> G3 (55), A B3 (59) -> C4 (60), S F4 (65) -> G4 (67). The seventh F4 rises to
G4 (degree 5) in V4/3 -> I6: no finding (`hn.seventh_rising_43`).

## 11. `cad.type`: cadence type at phrase ends

**Definition.** Inputs: key, chord map, phrase ends. For each phrase end tf: the final span starts at tf, the
penultimate span is the span ending at tf (both known, else not applicable with `unknown_chord`). *Root position* of a
span: its bass pitch class equals the chord root. *Top*: the pitch of the highest voice's last note with onset in the
final span; if it has none there, its note sounding at tf - 1 when that note's onset is in the penultimate span;
otherwise top is none. Classified in this order (minor forms in brackets); the first row that matches gives the
finding, `subtype` the type; location tf; voices (highest, lowest); severity info; evidence key, penultimate and final
roman, bass and top pitches, `iac_reason`, `none_reason`.

| subtype | penultimate | final | condition |
|---|---|---|---|
| PAC | V or V7 | I (i) | penultimate bass a chord tone; both spans root position; top = tonic |
| IAC | V, V7, viio, viio7 | I (i) | penultimate bass a chord tone; not PAC; `iac_reason` lists every unmet PAC condition: `inversion` (either span not root position), `soprano_not_tonic` (top another pitch class), `no_top` (top none), `leading_tone_chord` (penultimate viio or viio7) |
| DC | V or V7 | vi (VI) | none |
| PC | IV (iv) | I (i) | none |
| HC | any | V (triad) | final span root position |
| none | any | any | no row above matches; `none_reason`: `v7_final` (final V7), `inverted_v_final` (final V not in root position), `v_to_iv` (V or V7 to IV or iv), `other` |

Every phrase end with known spans therefore has exactly one `cad.type` finding, so a checker that never looked can be
told from one that found no cadence. The penultimate-bass condition keeps a V over a tonic pedal from counting as an
authentic cadence (it gives `none`, `other`). A V -> I that is not at a phrase end is never a cadence.

**Sources.** [Hutchinson] 7.4 "Cadences" (authentic V-I, plagal IV-I, deceptive V-vi, half ending on V) and 13.1
"The Perfect Authentic Cadence" (both chords root position, tonic in the highest voice; otherwise imperfect);
[OMT-Cad] "Authentic and half cadences" (IAC when the melody ends on scale degree 3 or 5; the half cadence almost always
a root-position triad). [Huron2001] not applicable.

**Decisions.** D3: the broad IAC (Hutchinson) with `iac_reason`, so the narrower OMT reading (sol-do bass only) is
recovered by dropping `inversion` and `leading_tone_chord` cases. Conventions: DC only for V(7) -> vi (VI); HC only for
a root-position V triad (a V7 ending is `none`, `v7_final`; some texts call it a half cadence, so its fixtures carry
`reading_dependent: "hc_v7"`; V -> IV is `none`, `v_to_iv`, tagged `dc_broad`); no position condition for PC; a minor
v -> i is no cadence. The top reading (last onset in the final span) makes an appoggiatura or suspension over the final
chord resolve before the top is taken.

**Worked example 11a (PAC).** C major; V at 1:3 (2 beats), I at 2:1 (4 beats); phrase end 2:1 (tick 1920).
B G2 (43) -> C3 (48), T B3 (59) -> C4 (60), A D4 (62) -> E4 (64), S D5 (74) -> C5 (72). Root position, top C: PAC.

**Worked example 11b (IAC).** Worked example 9a with phrase end 1:3: top G (degree 5): IAC,
`iac_reason: [soprano_not_tonic]`.

**Worked example 11c (HC).** I at 1:3: B C3 (48), T G3 (55), A E4 (64), S C5 (72); V at 2:1 (4 beats): B G2 (43),
T G3 (55), A D4 (62), S B4 (71); phrase end 2:1: HC.

**Worked example 11d (PC).** IV at 1:3: B F2 (41), T A3 (57), A C4 (60), S F4 (65); I at 2:1: B C3 (48),
T G3 (55), A C4 (60), S E4 (64); phrase end 2:1: PC.

**Worked example 11e (DC).** V at 1:3: B G2 (43), T D3 (50), A B3 (59), S G4 (67); vi at 2:1: B A2 (45), T C3 (48),
A C4 (60), S E4 (64); phrase end 2:1: DC.

**Worked example 11f (PAC under an appoggiatura).** As 11a but S D5 (74) at 2:1 for 1 beat, then C5 (72) at 2:2 for
3 beats: the top is C5 (last onset in the final span): PAC (`cd.pac_appoggiatura`).

**Worked example 11g (no cadence type).** I at 1:3: B C3 (48), T G3 (55), A E4 (64), S C5 (72); V7 at 2:1 (4 beats):
B G2 (43), T F3 (53), A D4 (62), S B4 (71); phrase end 2:1: `cad.type` subtype `none`, `none_reason: v7_final`
(`hn.cadence_v7_end`).

## 12. `key.estimate`: key-finding procedure

**Definition.** Input: a passage (all voices, or a stated subset). Build the 12-element pitch-class vector x (index 0
= C): the total duration in beats of each pitch class (ties merged, rests ignored; `input: duration`). For each of the
24 keys (12 tonics x major, minor), rotate the profile of the chosen profile set to the tonic and compute the score by
the matching function; the estimate is the best-scoring key. Every result records `profile`, `match`, `input`, the
key, its score, the runner-up, the margin and `tied`, plus the product parameters `bass_weight` and `final_root_boost`
(MG-736; 1.0 and none for the plain procedure).

**Sources.** Profiles: [KK1982], [Temperley1999], [AS2013] (values via [OpenImpl], section 12.1). Procedure: the
Krumhansl-Schmuckler duration-weighted correlation procedure (Krumhansl 1990, not read and not cited as a source here)
as implemented in partitura's `key_identification.py` [OpenImpl]; Euclidean distance for AS as stated in the [AS2013]
abstract. With the `temperley` profile this is "the KS procedure with the Temperley 1999 profile", not Temperley's
own 1999 model, which per its abstract works segment-wise with a modulation penalty (formula not read; not part of
this procedure).

**Output and scoring.** A `key.estimate` result is one `mg.theory.finding/1` object over all voices (`voices` all
names in role order, `tracks` all indexes), at tick 0 (bar 1, beat 1), with the key in `evidence.key` (or null and a
`reason`). A labelled passage lists `acceptable` keys. The result is correct when its key is in `acceptable`; when
`acceptable` is empty only key null is correct. When the result is `tied`, it is correct when any key tied for best is
in `acceptable`. The construction key of a fixture (`construction_key`) describes how it was built and is not a
required output.

### 12.1 Profiles

Index 0 is the tonic, then ascending semitones.

| profile | mode | values | provenance | status |
|---|---|---|---|---|
| `kk` (Krumhansl-Kessler 1982) | major | 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 | music21, Essentia, partitura agree | agreed implementations; 1982 table not read |
| `kk` | minor | 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 | same | agreed implementations |
| `temperley` (Temperley 1999) | major | 5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0 | Essentia (attributed to Temperley 1999); partitura (same values) | agreed implementations; 1999 table not read |
| `temperley` | minor | 5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0 | same | agreed implementations |
| `as` (Albrecht-Shanahan 2013) | major | variant 1: 0.238, 0.006, 0.111, 0.006, 0.137, 0.094, 0.016, 0.214, 0.009, 0.080, 0.008, 0.081 | justkeydding `albrecht_shanahan1` only | **GAP: unverified** |
| `as` | minor | variant 1: 0.220, 0.006, 0.104, 0.123, 0.019, 0.103, 0.012, 0.214, 0.062, 0.022, 0.061, 0.052 | same | **GAP: unverified** |

**GAP (Albrecht-Shanahan).** One open implementation holds two unexplained variants (`albrecht_shanahan1` above and
`albrecht_shanahan2`); neither says which is the published table, and the 2013 paper was not read. **MG-736 must
verify the values against the paper before entering them**; until then no result may present `as` values as published.
No MG-725 fixture label depends on any profile value.

**Naming pitfall.** The identifier "temperley" in music21 (`TemperleyKostkaPayne`) and in justkeydding names the
Kostka-Payne corpus profile of Temperley 2007, not the 1999 profile above. Profiles are named here by work and year
only; a library identifier is never enough.

### 12.2 Matching

- `pearson` (decision D6, for `kk` and `temperley`): Pearson correlation r(x, rotated profile); best = largest r.
- `euclidean` (decision D6, for `as`): x and the profile each normalised to sum 1; Euclidean distance over the 12
  pitch classes; best = smallest distance.
- `margin` = score(best) - score(runner-up) (for distance: runner-up minus best). No ambiguity threshold is defined
  (no source gives one); fixtures label ambiguous classes with sets of acceptable keys.

### 12.3 Ties and undefined input (decision D7)

Two scores are tied when |best - score| <= 1e-9 (an absolute tolerance, not rounding, so every language gives the
same ties). All keys tied for best are reported; the reported key is the one with the lowest tonic pitch class, major
before minor, and `tied: true`. An empty passage gives `key: null, reason: "empty"`; a
vector with zero variance (every pitch class equal) gives `key: null, reason: "flat_distribution"`; a key is never
invented.

**Worked example 12a.** C4 D4 E4 F4 G4 A4 B4 in quarter notes, then C5 for 2 beats: x = (C 3, D 1, E 1, F 1, G 1, A 1,
B 1, others 0). `kk`, `pearson`: C major r = 0.9061, runner-up A minor 0.7142, margin 0.1919. `temperley`: C major
0.8618, runner-up F major 0.6065.

**Worked example 12b (tie).** A natural minor scale A..A with the final A for 2 beats: `temperley`: A minor 0.6490,
then F major and C major tied at 0.6065 (second place tied).

**Worked example 12c (first-place tie).** Only pitch class C sounds: `temperley`: C major and C minor both r = 0.4575
(the two profiles hold the same values at the tonic and the same multiset elsewhere); D7 reports C major,
`tied: true`, tied keys [C major, C minor].

**Worked example 12d (non-C tonic).** G4 A4 B4 C5 D5 E5 F#5 in quarter notes, then G5 for 2 beats: `kk`, `pearson`:
G major r = 0.9061, runner-up E minor 0.7142 (12a rotated by 7: a checker that rotates the profile the wrong way fails
here and not on 12a).

## 13. Hard negatives (near misses)

A hard negative looks like a finding of its rule but is none under this document (for `cad.type`: none of the five
cadence types, so its only finding is subtype `none`). Named by MG-725:

| label | rule | why not a finding |
|---|---|---|
| `hn.contrary_fifths` | vl.parallel_fifths | fifth to fifth by contrary motion (D4; tagged `consecutive`) |
| `hn.fifths_across_rest` | vl.parallel_fifths | a rest in one voice breaks the transition (D5; tagged `rest_bridged`) |
| `hn.fifth_to_twelfth_contrary` | vl.parallel_fifths | 7 -> 19 by contrary motion (D4; tagged `consecutive`) |
| `hn.static_doubled_octave` | vl.parallel_octaves_unisons | both voices hold or re-strike: static motion |
| `hn.inner_lt_descends` | vl.unresolved_leading_tone | inner-voice exception into I (example 9c) |
| `hn.crossing_one_onset` | vl.voice_crossing | run length 1 < 2 (D1; tagged `strict`) |
| `hn.spacing_exact_octave` | vl.spacing_upper | exactly 12 is not wider than an octave |

Further near misses used by the fixtures (each rule has at least one): `hn.oblique_fifth` (one voice holds, the other
leaps an octave: 7 -> 19 or 19 -> 7, oblique), `hn.unequal_fifths` (7 -> 6 similar), `hn.octave_shift_fifth` (both voices move a
whole octave: example 3d), `hn.contrary_octaves` (class 0 -> 0 contrary, tagged `consecutive`),
`hn.octaves_across_rest` (tagged `rest_bridged`), `hn.hidden_upper_step` (outer pair into class 0 or 7, the upper voice
steps), `hn.hidden_lower_step` (only the lower voice steps; tagged `upper_step`), `hn.hidden_inner` (both leap into
class 0 or 7 in a pair that is not the outer pair), `hn.adjacent_unison` (adjacent voices in a unison that is held or
re-struck, never moving, at two onsets), `hn.voice_overlap` (the lower voice moves above the upper voice's previous
pitch without inverting), `hn.spacing_bass_pair` (the pair with the bass wider than an octave), `hn.range_on_bound` (a
note exactly on a profile bound), `hn.lt_held_dominant` (leading tone held across V -> V7, then resolved),
`hn.lt_non_dominant` (the leading-tone pitch class in a chord without dominant function, not resolved),
`hn.lt_line_ends` (the voice rests at the change of function: example 9e), `hn.seventh_held_chord_tone` (seventh held
into a chord that keeps it, then resolved), `hn.seventh_resolved` (seventh down by step), `hn.seventh_rising_43`
(example 10c), `hn.cadence_v7_end` (phrase ends on V7; `none`, tagged `hc_v7`), `hn.cadence_v_inverted_end` (phrase
ends on an inverted V; `none`), `hn.cadence_v_departure` (V -> IV at the phrase end; `none`, tagged `dc_broad`),
`hn.cadence_midphrase` (V -> I inside the phrase; the phrase ends I -> IV; `none`).

## 14. Lead decisions (reversible, 2026-12-05)

| id | question left open by the sources | decision |
|---|---|---|
| D1 | Does a one-onset crossing count? | No: at least 2 consecutive inverted onsets; `hn.crossing_one_onset` stays a negative (`strict`). A time-based persistence reading is deferred (section 16). |
| D2 | Hidden-interval exception | Huron 2001: either outer voice moving by step exempts; lower-only-step cases tagged `upper_step`. |
| D3 | IAC breadth | Broad (Hutchinson) with `iac_reason`. |
| D4 | Contrary-motion consecutive fifths and octaves | Not findings (parallel only); tagged `consecutive`. |
| D5 | Does a rest break a pair? | Yes, any rest in either voice between the two onsets. |
| D6 | Matching for Albrecht-Shanahan | Euclidean distance on normalised vectors; Pearson for KK and Temperley. |
| D7 | Tie-break and flat input | Tied when within 1e-9 (absolute), all ties reported, lowest tonic then major first, `tied: true`; `key: null` with reason for flat or empty input. |

A reversed decision is a new definitions file and a new fixture set, never an edit of this one.

## 15. Located-finding JSON (`mg.theory.finding/1`)

Every checker (reference, product) and every fixture label uses this object. Fields:

| field | type | meaning |
|---|---|---|
| `schema` | string | `"mg.theory.finding/1"` |
| `rule_id` | string | `vl.parallel_fifths`, `vl.parallel_octaves_unisons`, `vl.hidden_outer`, `vl.voice_crossing`, `vl.spacing_upper`, `vl.range`, `vl.unresolved_leading_tone`, `vl.unresolved_seventh`, `cad.type`, `key.estimate` |
| `subtype` | string or null | `octave`/`fifth` (hidden_outer), `above`/`below` (range), `PAC`/`IAC`/`HC`/`PC`/`DC`/`none` (cad.type), else null |
| `definitions_sha256` | string | sha256 of this file |
| `tracks` | array of int or null | 0-based voice indexes in role order (the index in the plain note list); in the SMF, voice k is track k + 1 (track 0 holds tempo and meter) |
| `voices` | array of string | voice names, upper first; one name for single-voice rules |
| `bar`, `beat`, `tick` | int, number, int | location (section 2 formula) |
| `severity` | string | `warning` or `info` (as stated per rule) |
| `evidence` | object | rule-specific, as stated per rule; `cad.type` adds `iac_reason` (sorted list) and `none_reason` (string or null), `key.estimate` the fields of section 12 |
| `label_source` | string | `"checker"` or `"construction"` |

Two findings match when `rule_id`, `subtype`, `voices` and `tick` are equal (and, for `cad.type`, `iac_reason` and
`none_reason`). `key.estimate` results are scored by section 12 instead.
Example:

```json
{"schema": "mg.theory.finding/1", "rule_id": "vl.parallel_fifths", "subtype": null,
 "definitions_sha256": "<sha256 of this file>", "tracks": [0, 1], "voices": ["U", "L"], "bar": 1, "beat": 3.0,
 "tick": 960, "severity": "warning",
 "evidence": {"from": {"tick": 0, "pitches": [74, 67]}, "to": {"tick": 960, "pitches": [76, 69]},
              "intervals_semitones": [7, 7], "motion": "parallel"},
 "label_source": "checker"}
```

## 16. Deferred (red team 2026-12-05)

Not decided by this file; each goes to the MG-725 follow-up (id assigned in the amendment window) or the named
feature, as a new definitions file where it changes a rule:

- A time-based persistence reading of voice crossing (red-team finding 4) instead of D1's onset count.
- Pop texture: a declared, versioned voice-separation step for polyphonic pad tracks and the scope of spacing,
  crossing and the leading-tone rule on melody and pad voices (finding 10); until then pop findings are a convention.
- Preprocessing of performed MIDI (snapping onsets, bridging short rests) before D5 (finding 3; MG-742).
- An LT or seventh left by a leap inside the ending span (the ambiguous clause of finding 5).
- Diminished fifth to perfect fifth in similar motion (finding 18).
- Further fixtures (finding 13): ornamented fifths, several findings at one tick, a retardation and a suspended
  seventh planted in generated passages, a melody rest at a phrase end, and an Albrecht-Shanahan Euclidean example
  (waits for the MG-736 verification of the values).
