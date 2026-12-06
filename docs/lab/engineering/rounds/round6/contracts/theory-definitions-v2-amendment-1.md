# Theory definitions version 2, amendment A1 (MG-882)

- Amendment A1 to version 2, `docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md`, sha256
  202eeebd3eed9754cdf9ac4f4ea516669e3fd41d6cd655d8864bad4d50ab4760 (frozen at MG-874 pass; not edited).
- A1 changes no rule. It fixes the reading of one V6 sentence and records the version 2 labels that MG-874's C2
  relabel left with a version 1 verdict. Findings keep `definitions_sha256` = the version 2 sha256; readers of
  version 2 read this amendment with it.
- Source: rows B1 and B2 of `contracts/theory-reference-protocol.md` section 12.4 (MG-875 adjudication, "text
  decides"). Fixtures: `tests/r6/theory/fixtures-v2/` (the manifest records this file's sha256 under `amendments.A1`;
  labels changed here list `A1` in `changes`). Written by `python -I scripts/experiments/validity.py theory write-v2`
  and checked by `theory check-v2` (CTest `governance.r6_theory_definitions_v2`).
- Status: research recheck pending (A1.3). Recording the recheck result updates only the status line and the result
  line of A1.3 (and regenerates the fixture manifest); any other change is amendment A2 or a version 3 file.

## A1.1 Reading of V6

V6 ends: "`hn.crossing_one_onset` of version 1 (one inverted quarter) stays a negative." This sentence names the
version 1 label: the frozen version 1 fixtures keep `hn.crossing_one_onset` a negative under D1. It does not state a
version 2 verdict. Under version 2 the V6 rule decides alone: a maximal run of inverted elements whose pair stays
inverted for at least one beat (480 ticks at the fixture PPQ) is a finding, also with a single inverted onset. A
version 2 passage built as `hn.crossing_one_onset` whose one inverted onset lasts a beat or more therefore has one
`vl.voice_crossing` finding. With this reading no sentence of V6 calls such a passage a negative.

Relabelled by A1.1 (row B1): one `vl.voice_crossing` finding each, severity warning.

| passage | voices | tick | persistence_ticks |
|---|---|---|---|
| we-3c | U, L | 960 | 960 |
| we-6b | U, L | 480 | 480 |
| hn.crossing_one_onset-chorale-k01min-0087 | A, T | 960 | 960 |
| hn.crossing_one_onset-chorale-k04min-0093 | S, A | 6720 | 960 |
| hn.crossing_one_onset-two_voice-k00maj-0084 | U, L | 2400 | 480 |
| hn.crossing_one_onset-two_voice-k03maj-0090 | U, L | 960 | 480 |

## A1.2 V8 verdicts on relabelled passages

V8 item 2: "that last tendency-tone note is n and item 1 applies from it"; "A leading tone that steps away and does
not come back within the window is a finding at n's onset". The C2 relabel kept the version 1 verdict on these 15
passages; under V8 each voice listed leaves its tendency tone inside the ending span for another note and does not
reach the resolution within the beat. Severity `info` for the melody M of a pop passage (V7), `warning` otherwise.

| passage | rule | findings (voice tick severity) |
|---|---|---|
| cd.pac_appoggiatura-pop-k04min-0201 | vl.unresolved_leading_tone | M 960 info; M 4800 info |
| hn.cadence_v_departure-pop-k03maj-0210 | vl.unresolved_leading_tone | M 4800 info |
| hn.contrary_octaves-pop-k03min-0043 | vl.unresolved_leading_tone | M 2880 info |
| hn.hidden_inner-pop-k05min-0071 | vl.unresolved_leading_tone | M 2880 info |
| hn.hidden_upper_step-pop-k03maj-0066 | vl.unresolved_leading_tone | M 2880 info; M 5760 info |
| hn.lt_line_ends-pop-k02maj-0160 | vl.unresolved_leading_tone | M 5760 info |
| hn.lt_non_dominant-pop-k07maj-0163 | vl.unresolved_leading_tone | M 5760 info |
| hn.range_on_bound-chorale-k03min-0139 | vl.unresolved_leading_tone | A 4800 warning |
| hn.seventh_held_chord_tone-chorale-k00maj-0180 | vl.unresolved_leading_tone | T 3840 warning |
| hn.seventh_held_chord_tone-chorale-k01min-0183 | vl.unresolved_leading_tone | A 960 warning |
| hn.seventh_held_chord_tone-chorale-k03maj-0186 | vl.unresolved_leading_tone | S 3840 warning |
| hn.spacing_bass_pair-pop-k05min-0119 | vl.unresolved_leading_tone | M 5760 info |
| hn.spacing_exact_octave-pop-k03maj-0114 | vl.unresolved_leading_tone | M 960 info; M 5760 info |
| hn.spacing_exact_octave-pop-k05maj-0118 | vl.unresolved_leading_tone | M 2880 info |
| hn.seventh_held_chord_tone-chorale-k04min-0189 | vl.unresolved_seventh | A 2880 warning |

17 leading-tone findings and one seventh finding (18, 13 of them `info`).

## A1.3 Research recheck (requested, not yet recorded)

Research rechecks before this freeze is final:
1. the A1.1 reading of V6;
2. the 21 corrected labels above;
3. one open question: in `hn.seventh_held_chord_tone-chorale-k00maj-0180` (tenor B3 at 3840, G3 at 4800 inside V7,
   G3 over I) and `-k01min-0183` (alto B#3 at 960, G#3 at 1920 inside V7, G#3 over i) an inner voice leaves the
   leading tone for scale degree 5 one chord before the change of function. TD 9 step 4 (inner-voice exception)
   stays in force by V8 item 3 but tests r, which TD 9 step 3 defined and V8 item 1 replaced; the adjudication applied
   no exception. If research reads step 4 as covering degree 5 reached inside the ending span, the two labels and the
   reference change together in a later feature (amendment A2 or version 3).

Recheck result: pending.
