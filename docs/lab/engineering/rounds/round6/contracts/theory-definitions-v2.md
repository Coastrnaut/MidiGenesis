# Theory definitions, version 2 (MG-874)

- Version: 2. Base: version 1, `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`, sha256
  c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8 (frozen by MG-725; never edited).
- This file is a delta: version 2 is version 1 plus the changes C1-C13 below. Where this file says nothing, version 1
  applies word for word. Section numbers "TD n" refer to version 1.
- Fixtures: `tests/r6/theory/fixtures-v2/` (manifest schema `mg.theory.fixture_manifest/2`, which records the sha256
  of this file). Authored and checked by `python -I scripts/experiments/validity.py theory write-v2` and
  `theory check-v2` (CTest `governance.r6_theory_definitions_v2`); loaded by CTest `core.r6_theory_fixtures_v2_load`.
- Readers: the reference checker (MG-728) and the product checkers (MG-736, MG-742, MG-753) once they implement
  version 2 under new ids; experiments E51 and E52. Findings keep the schema `mg.theory.finding/1` (TD 15) with
  `definitions_sha256` = the sha256 of this file.
- Status: frozen at MG-874 pass. A later change is a version 3 file, never an edit of this one.
- Implementation status "pending" means no checker implements the change yet; "n/a" means the change is labels or
  fixtures only.

## Change log

| id | source finding | section | fixtures | implementation |
|---|---|---|---|---|
| C1 | MG-725 red team (not-applicable vocabulary used by the version 1 labels but not named in TD); MG-742 and MG-753 not-applicable reasons | V1 | every version 2 label (`rules_not_applicable`) | n/a |
| C2 | MG-742 B1, MG-728 B4, MG-753 M5 (label content) | V2 | the 31 `we-*` and 108 `hn.*` labels | n/a |
| C3 | MG-753 m3a, MG-728 M2 (`we-10c` chord-map bass) | V3 | `we-10c` | n/a |
| C4 | MG-753 m1 (`cd.pac_appoggiatura` naming) | V4 | the two `cd.pac_appoggiatura` passages, `cd.pac_appoggiatura_nct` | n/a |
| C5 | MG-742 M4 and P-RD1 (held or prepared tendency tones) | V5 | `lt.tied_into_i`, `sv.prepared_unresolved`, `sv.prepared_resolved` | pending |
| C6 | MG-725 finding 4 (time-based crossing persistence) | V6 | `vc.crossed_whole`, `vc.crossed_restruck` | pending |
| C7 | MG-725 finding 10 (pop texture, voice separation) | V7 | `pf.crossed_pop` (pop passage) | pending |
| C8 | MG-725 finding 5 (ornamented tendency tones) | V8 | `hn.lt_retardation`, `hn.seventh_suspended`, `lt.passing_away`, `cd.pac_appoggiatura_nct` | pending |
| C9 | MG-725 finding 11 (melody rest at a phrase end) | V9 | `cd.top_rest` | n/a |
| C10 | MG-725 finding 13 (fixture coverage) | V10 | `pf.crossed_pop`, `pf.beat_2_5`, `hn.fifths_ornamented`, `multi.octaves_and_fifths` | n/a |
| C11 | MG-725 finding 18 (diminished to perfect fifth) | V11 | `dp.similar`, `hn.dp_contrary` | pending |
| C12 | MG-725 finding 22 (spacing runs and rests) | V12 | `sp.rest_in_run` | n/a |
| C13 | MG-725 finding 3 (performed MIDI preprocessing) | V13 | none (a preprocessing requirement) | pending |

## V1. Not-applicable reasons (C1)

A located rule that cannot be checked on a passage reports no finding and one not-applicable reason. Rule level
(the whole passage):

| reason | rules | condition |
|---|---|---|
| `no_upper_pair` | `vl.spacing_upper` | fewer than three voices (no adjacent pair without the lowest voice, TD 7) |
| `no_chord_map` | `vl.unresolved_leading_tone`, `vl.unresolved_seventh`, `cad.type` | the passage has no chord map |
| `no_key` | `vl.unresolved_leading_tone`, `vl.unresolved_seventh`, `cad.type` | no key is supplied (TD 2 "Key input") |
| `no_phrase_end` | `cad.type` | the passage has no phrase end |

Location level: `unknown_chord` (TD 2 "Chord map": a boundary or phrase end touching an unknown span). A label's
`rules_not_applicable` maps each located rule that is not applicable to one reason; when several apply, the first in
the order `no_upper_pair`, `no_chord_map`, `no_key`, `no_phrase_end` is recorded (the order the version 1 labels already
follow). The located rules are the nine rules of TD 3-11 and, in version 2, `vl.dim_to_perfect_fifth` (V11), which is
never rule-level not applicable.

## V2. Label content (C2)

- A worked example's *checker family* is the rule set of the TD section in its id (`we-<section><letter>`): sections 3-10
  the eight `vl.*` rules, section 11 `cad.type`, section 12 `key.estimate`.
- Version 2 worked-example labels: `expected_absent` = the family minus the rules that have an `expected` finding;
  `rules_not_applicable` per V1 over the nine version 1 located rules. A family rule that is not applicable is also in
  `expected_absent` (it has no finding either way). `key.estimate` examples are scored by TD 12.
- Version 2 hard-negative labels: a rule with an `expected` finding is removed from `expected_absent` (the twelve
  `hn.cadence_*` labels listed `cad.type` in both); `rules_not_applicable` is the version 1 value.
- Invariant (every version 2 worked-example and hard-negative label): `expected` or `expected_absent` is non-empty, and
  no rule is in both. Version 1 labels are not changed; version 2 labels carry `base_label_sha256` (the version 1 label
  bytes) and `changes` (the C ids applied).
- Version 2 rules change verdicts only on the passages relabelled or added here; the other version 1 rule passages
  stay version 1 fixtures and are scored with version 1.

## V3. `we-10c` chord-map bass (C3)

The chord map's `bass_pc` of a span is the pitch class the lowest voice sounds at the span onset (TD 2 *bass*). In
`we-10c` (TD 10 worked example 10c) the version 1 notes file gave the root (G, C) while the bass voice sounds D (pc 2)
under V7 and E (pc 4) under I. The version 2 notes file sets `bass_pc` 2 and 4 and the symbols `G7/D` and `C/E`; the
notes are unchanged, so the version 1 label (no finding) holds.

## V4. Appoggiatura fixture names (C4)

The two version 1 passages `cd.pac_appoggiatura-*` sound a chord tone on top at the final onset (no non-chord tone).
Their version 2 labels carry `case_v2: "cd.pac_chord_tone_top"`; their findings are unchanged. The new passage
`cd.pac_appoggiatura_nct` plants a real appoggiatura: over the final I the top voice sounds D5 (a non-chord tone) at
the phrase end and resolves to C5 an eighth later inside the final span. *Top* (TD 11) is C5, so the cadence is PAC;
by V8 the soprano leading tone of the V resolves through the one non-chord tone, so there is no
`vl.unresolved_leading_tone` finding (version 1 reported one).

## V5. Held or prepared tendency tones (C5)

Replaces TD 9 step 1 and the matching clause of TD 10: the note checked at a boundary tc is the voice's note *sounding
at tc - 1*, whatever its onset. A leading tone tied over from before the ending span, or a seventh prepared in the
previous chord and held into the seventh chord, is checked; the finding's location is that note's onset (it can lie
before the ending span). Steps 2-5 of TD 9 and the resolution rule of TD 10 are unchanged (with V8). Fixtures:
`lt.tied_into_i` (B4 held from iii through V, then G4 over I: finding), `sv.prepared_unresolved` (F4 prepared in ii,
held through V7, then G4: finding), `sv.prepared_resolved` (the same, then E4: no finding).

## V6. Voice-crossing persistence (C6)

Replaces D1 for version 2: a maximal run of inverted elements of E(i, j) (TD 6) is a finding when it has at least two
inverted onsets (D1) *or* the pair stays inverted for at least one beat (PPQ ticks; 480 at the fixture PPQ), measured
from the run's first inverted onset to the first later time at which the pair is not inverted or either voice stops
sounding. Evidence adds `persistence_ticks`. A crossed whole note (one onset, 1920 ticks) and four re-struck crossed
quarters are the same finding: `vc.crossed_whole` and `vc.crossed_restruck` have the same match key (TD 15) and the
same evidence `persistence_ticks` 1920. `hn.crossing_one_onset` of version 1 (one inverted quarter) stays a negative.

## V7. Pop texture (C7)

- Voice separation `sep/1`: a polyphonic pad track (overlapping notes in one track) is split before any rule runs. At
  each onset in the track the sounding notes are ranked by pitch, highest first; rank k is line k (k = 1, 2, ...). The
  lines take the track's place in role order, highest first. Every finding on a separated line records
  `separation: "sep/1"` in its evidence.
- Scope on pop passages (M > C1 > C2 > C3 > Bs): `vl.spacing_upper`, `vl.voice_crossing` and
  `vl.unresolved_leading_tone` are verdicts (severity warning) on C1-C3 and their pairs; on the melody pair M-C1 and on
  M itself they are reported with severity `info`, kept apart from chorale results. Other rules are unchanged.
- Fixture: `pf.crossed_pop` is a pop passage (C10); its finding is on C1-C2.

## V8. Ornamented tendency tones (C8)

Replaces TD 9 step 3 and the matching clause of TD 10:

1. A leading tone (seventh) n resolves when its voice reaches the resolution pitch (n.pitch + 1; for a seventh
   n.pitch - 1 or - 2) by an onset in [tc, tc + 480], with at most one other note between n and that onset, and that
   note is a non-chord tone (its pitch class is not in the chord span sounding at its onset). So a retardation, a
   suspension and an appoggiatura at tc that resolves within the beat are resolved.
2. A tendency tone left inside the ending span: when the voice's note sounding at tc - 1 (V5) is not the tendency
   tone, but the voice's last onset of the tendency pitch class in [ta, tc) is followed by other notes before tc, that
   last tendency-tone note is n and item 1 applies from it (its later notes in the span count as the notes between).
   A leading tone that steps away and does not come back within the window is a finding at n's onset.
3. TD 9 step 2 (a rest ends the line) and step 4 (inner-voice exception) are unchanged.

Fixtures: `hn.lt_retardation` (B4 held over tc, C5 an eighth later: no finding), `hn.seventh_suspended` (F4 held over
tc, E4 an eighth later: no finding), `lt.passing_away` (B4, A4 inside V, G4 over I: finding at B4),
`cd.pac_appoggiatura_nct` (V4).

## V9. Melody rest at a phrase end (C9)

Fixture `cd.top_rest`: the highest voice stops before the phrase end (no onset in the final span and no note sounding
at tf - 1), so *top* is none and V -> I in root position is IAC with `iac_reason` [`no_top`]. The leading tone in that
voice ends its line with the rest (TD 9 step 2): no `vl.unresolved_leading_tone` finding. No rule text changes.

## V10. Fixture coverage (C10)

New passages, no rule text changes: `pf.crossed_pop` (parallel fifths into a crossed pair in a pop passage; the pair
is inverted for less than a beat, so no crossing finding), `pf.beat_2_5` (parallel fifths planted at beat 2.5, off the
chord change), `hn.fifths_ornamented` (fifths on consecutive beats with a passing note between: no pair transition
from fifth to fifth, no finding), `multi.octaves_and_fifths` (S-B parallel octaves and A-T parallel fifths at one tick,
two findings). Deferred: the Albrecht-Shanahan Euclidean key example waits for MG-876 (values not yet verified).

## V11. `vl.dim_to_perfect_fifth` (C11)

New rule. For every pair of voices (all pairs, as TD 3), a finding at each pair transition t1 -> t2 whose motion is
similar (TD 2) with interval class 6 at t1 and 7 at t2. Location t2; voices (upper, lower); severity warning; evidence
the pitches at t1 and t2 and the two intervals. Rests break transitions (D5). Contrary or oblique motion is not a
finding (`hn.dp_contrary`); TD 3 still excludes class 6 from `vl.parallel_fifths`. Fixtures: `dp.similar` (F5/B4 to
G5/C5: finding), `hn.dp_contrary` (F5/B4 to G5/C4: no finding).

## V12. Spacing runs and rests (C12)

States what TD 7 implies: spacing runs are over the elements of E(i, j); a time when either voice rests is not an
element, so a rest does not end a spacing run (as for crossing, TD 6). Fixture `sp.rest_in_run` (S-A over an octave,
the alto rests one half note and returns over an octave below the held soprano: one finding, run [0, 1920]).

## V13. Performed MIDI (C13)

Before the definitions apply to performed or humanised MIDI, a located checker applies the declared preprocessing step
`pre/1` and records `preprocessing: "pre/1"` in its report: each onset and end within PPQ/16 ticks (30 at PPQ 480) of a
PPQ/4 or PPQ/6 grid point moves to that point (the nearest; PPQ/4 first on a tie), and a rest shorter than PPQ/4 ticks
(120 at PPQ 480) inside a line is bridged by extending the earlier note. Input that stays off the grid after `pre/1` is
reported as diagnostic, not as verdicts. This carries MG-725 finding 3 into the located checkers' requirements
(MG-742 named in TD 16); the implementation is pending.

## Labels of new passages

New passages are labelled by construction. Their labels list `scored_rules` (the rules the passage is built to test);
`expected` holds every finding of those rules and `expected_absent` the scored rules without one. Other rules are not
scored on these passages.
