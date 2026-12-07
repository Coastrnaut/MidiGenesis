# Contract: cadence checker (MG-753, R6-217)

The product's located cadence checker. Header `include/midigenesis/theory/checkers_harmony.h` (namespace `mg::theory`,
Qt-free, no I/O, no clock), implementation `src/theory/checkers_harmony.cpp`. It classifies the cadence at every phrase
end by section 11 of the frozen theory definitions (`theory-definitions.md`, sha256
c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8) and reports `mg.theory.finding/1` objects (rule
`cad.type`, severity `info`, `label_source` `checker`) in two separately reported modes. Readers: MG-756 seam metrics,
MG-757 studio theory CLI, experiment E17. Spec and API contract:
`specs/753-mg-753-located-harmony-and-cadence-checkers/` (spec.md, contracts/cadence-checker-api.md).

## API

| function | result |
|---|---|
| `labelSpan(c, start, end, key, voiceOrder, options)` | `SpanLabel`: the chord of the notes sounding in [start, end) as a roman of `key`, `unknown`, or `unlabelled` with a reason |
| `checkCadencesChordMap(c, options)` | chord-map report |
| `checkCadencesRealised(c, notesOnlyKeyResult, options)` | realised report; error `cadence.key_not_notes_only` when the MG-736 key result was not computed in `notes_only` mode |
| `checkCadencesRealisedWithKey(c, key, options)` | realised report with a supplied key (`key_source: supplied`) |
| `checkCadences(c, options)` | both reports; the only call of `analysis::estimateKeyWith(c, {mode = NotesOnly})` |
| `toJson(report)`, `toJson(result)` | canonical JSON (sorted keys); the result is `{schema: "mg.theory.cadence_result/1", realised_notes, chord_map}` |

Options: `phraseEnds` (declared phrase-end ticks; a declared empty list gives `no_phrase_end`, no section fallback),
`voiceOrder` (track indexes, highest first; otherwise tracks by mean pitch, highest first), `label.coverageFloor`
(default 2/3). No command line and no exit code: MG-757 adds `studio theory check`.

## The two modes

| | `realised_notes` | `chord_map` |
|---|---|---|
| reads | the notes, sections, time map and options; never the chord map or the declared key | the declared chord map (after the frozen same-chord merge), the declared key in effect at the phrase end, and the bass and top pitches of the lowest and highest voice |
| key | MG-736 `notes_only` estimate (`key_source: notes_only`, `key_estimate` = MG-736 `toJson`, `key_scope: song`) or a supplied key | declared (`key_source: declared`, `key_scope: phrase_end`) |
| spans | harmonic spans: beat windows labelled by `labelSpan`, equal labels merged, hard cuts at phrase ends and section boundaries, never at bass onsets; the final span starts at the phrase end, the penultimate span ends there | merged chord-map spans; a span declared without a roman is named from its root and pitch classes (reading R29) |
| phrase ends from sections | onset of the harmonic span holding E - 1 | onset of the merged chord span holding E - 1 |

Both modes share one implementation of the frozen section 11 table (PAC, IAC with sorted `iac_reason`, DC, PC, HC,
none with `none_reason`; the first matching row wins; `none_reason` takes the first applicable reason in the listing
order `v7_final`, `inverted_v_final`, `v_to_iv`, `other`). Finding `voices` are the names of the highest and lowest
voice, `tracks` their positions in the voice order used ([0, n - 1]); with an undeclared order the evidence adds
`composition_tracks`. Evidence: `key`, `penultimate`, `final`, `bass` [pen, fin], `top`, `iac_reason`, `none_reason`,
`family`; realised findings add `spans` {penultimate, final} and `labels` {penultimate, final} (the `SpanLabel` JSON).

## Labeller

Integer ticks per sounding pitch class (order 0..11) of every voice in the span. Candidates: 12 roots x maj, min, dim,
aug, dom7, maj7, min7, hdim7, dim7; eligible when root and third sound (sevenths: the seventh too). Seventh-superset
rule: a seventh chord containing an eligible triad is eligible only when every pitch class it adds to such a triad
sounds for more than half the span or from the span onset for at least one beat, so a passing tone never makes a triad
a seventh chord. Best coverage wins; reasons `empty`, `no_template`, `low_coverage` (below the floor), `tie` in that
order; ties within 1e-9 are broken by the key's vocabulary, then by the bass. Naming table (major): I, ii, ii7, iii,
IV, V, V7, vi, viio, viio7, viih7; (minor): i, iio, iih7, III, iv, V, V7, VI, viio, viio7. Anything else is `unknown`.

## Not applicable

Rule level (`tick: null`): `no_chord_map` (chord map), `no_key` (no declared key; realised: MG-736 key undefined, or
tied for first place with `detail: tied`; a key is never invented), `no_phrase_end`. Location level: `unknown_chord`
(an unknown or missing span, a roman outside the vocabulary such as minor v), `unlabelled_span` (realised; `detail` =
labeller reason), `no_penultimate` (realised, phrase end at tick 0), `unknown_phrase_end` (no span at E - 1, a declared
tick beyond the song, or `detail: shared_phrase_end` when two section ends give one tick). Every phrase end has exactly
one finding or one location-level entry per mode.

## Family vs subtype

The product's `classifyCadence` family is recorded as `family`; the frozen table decides the subtype.

| case | family | subtype |
|---|---|---|
| final V7 | half | none, `v7_final` |
| final V not in root position | half | none, `inverted_v_final` |
| V7 -> V (root position) | none | HC |
| minor v -> i | authentic | not checked: `unknown_chord` (v is outside the minor vocabulary) |
| viih7 -> I | none | none, `other` |

## Scope, limitations and the consumer rule

- `scope`: `declared_voices` (declared order), `monophonic_tracks`, `diagnostic_polyphonic` (a voice track with
  overlapping notes, listed in `polyphonic_tracks`; bass = lowest sounding pitch of the lowest track, top = highest
  pitch among the highest track's last onsets) or `diagnostic_unquantised` (any non-percussion onset or end off the
  PPQ/4 and PPQ/6 grids; count in `off_grid_notes`; takes precedence). `scope_flags` lists every flag.
- M10: polyphonic reports are diagnostics, not product verdicts, until MG-874 item 2 (voice separation). Pop results are
  reported apart from chorale results and are a convention of the frozen definitions (section 16).
  MG-890 adds the declared sep/1 option (`CadenceOptions::voiceSeparation`, theory v2 V7): with it each overlapping
  voice track is split into lines by pitch rank at each onset (equal pitches in note-list order), so no report is
  `diagnostic_polyphonic`; the report names `voice_separation` "sep/1" and the `separated_tracks`, and a finding on a
  line names its source track in `composition_tracks`. The default (no separation) is unchanged; the seam measure
  selects sep/1 under seam deviation 3.
- M5: realised reports carry `limitations: ["appoggiatura_at_tc"]`: a non-chord tone at a chord change can change the
  labelled chord and so the finding (a non-chord tone filling a whole beat at a span onset counts as a chord tone by
  metrical weight). The chord-map top reading resolves an appoggiatura inside the final span (we-11f).
- Consumer rule (FR-023, binding for MG-756 and E17/MG-785): boundaries whose scope is `diagnostic_polyphonic` or
  `diagnostic_unquantised` are excluded from primaries or reported separately with their counts, never pooled. All 24
  R6-004 songs are `diagnostic_unquantised` at MG-753.

## Reversible defaults

A1 coverage floor 2/3; A2 harmonic spans over beat windows; A3 undeclared voice order by mean pitch; A4 nine
candidate qualities; A5 tie-break vocabulary then bass; A10 seventh-superset thresholds; A11 grid PPQ/4 or PPQ/6;
R28 realised bass/top onset tolerance PPQ/16 (equal to the frozen readings on quantised input); R29 roman named from
root and pitch classes when the chord map declares none; R30 percussion = channel 10 or a Drums/Percussion role.

## Privacy and network

Pure functions over a composition: no file, network or provider access, 0 USD; reports hold musical data only.
