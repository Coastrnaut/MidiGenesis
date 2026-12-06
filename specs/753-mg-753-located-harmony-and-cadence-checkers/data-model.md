# Data model: Located harmony and cadence checkers (MG-753)

## CadenceOptions

| field | type | default | rule |
|---|---|---|---|
| phraseEnds | optional list of ticks | none | when set, used as is (sorted, duplicates removed); else section ends (FR-010) |
| voiceOrder | optional list of track indexes, highest first | none | when set, `voice_order: declared`; else mean pitch (FR-011) |
| suppliedKey | optional KeySignature | none | realised mode only, via the supplied-key entry |
| label | SpanLabelOptions | coverage floor 2/3 | labeller options |

## SpanLabel (labeller result)

| field | meaning |
|---|---|
| status | `labelled`, `unknown` (best chord outside the vocabulary) or `unlabelled` |
| roman | vocabulary roman when `labelled`; `unknown`; empty when `unlabelled` |
| reason | `empty`, `no_template`, `low_coverage`, `tie` (unlabelled only), else empty |
| root, quality, pitchClasses | chosen chord (labelled or unknown) |
| coverage | best coverage (0 when empty) |
| bass | lowest voice's pitch at the span start, or none |
| weights | 12 integers (ticks per pitch class, order 0..11) |
| tied | candidates tied for best (root, quality), for `tie` |

## CadenceFinding

The `mg.theory.finding/1` object of frozen section 15 with rule `cad.type`, severity `info`, `label_source` `checker`.
Evidence: `key` {tonic_pc, mode}, `penultimate`, `final` (romans), `bass` [pen, fin] (pitches or null), `top` (pitch
or null), `iac_reason` (sorted list), `none_reason` (string or null), `family` (classifyCadence name); realised mode
adds `spans` {penultimate [start, end], final [start, end]} and `labels` {penultimate, final} (SpanLabel JSON).

## NotApplicable

`{rule_id: "cad.type", tick: int|null, reason, detail}` (detail: labeller reason, `tied`, `shared_phrase_end`, or
empty); rule level (tick null): `no_chord_map`, `no_key`,
`no_phrase_end`; location level: `unknown_chord`, `unlabelled_span` (detail = labeller reason), `no_penultimate`,
`unknown_phrase_end`.

## CadenceModeReport

| field | meaning |
|---|---|
| mode | `realised_notes` or `chord_map` |
| definitions_sha256 | frozen definitions hash (constant in the source, checked by the test against the manifest) |
| key, key_source | key used; `notes_only`, `supplied` or `declared` |
| key_estimate | realised `notes_only` only: MG-736 `toJson` of the key result |
| key_scope | `song` (realised) or `phrase_end` (chord map) |
| voice_order | `declared` or `mean_pitch`; `voices` names in order |
| coverage_floor | realised only |
| scope | `declared_voices`, `monophonic_tracks` or `diagnostic_polyphonic` (FR-018); `polyphonic_tracks` lists indexes |
| limitations | realised: `["appoggiatura_at_tc"]` (FR-019) |
| scope_flags, off_grid_notes | every scope flag that applies; count of off-grid notes (FR-018) |
| spans | realised: harmonic spans [start, end, label] of the whole song (FR-006) |
| phrase_ends | ticks checked |
| findings | CadenceFinding list sorted by tick |
| not_applicable | NotApplicable list sorted by (tick, reason), rule level first |

## CadenceResult

`{schema: "mg.theory.cadence_result/1", realised_notes: CadenceModeReport, chord_map: CadenceModeReport}`.

## Planted ambiguous span (tests/r6/theory/cadence/ambiguous-spans.json)

`{id, key {tonic_pc, mode}, notes [{voice, tick, dur, pitch}], span [start, end], expected {status, roman|null,
reason|null}, why}`; at least one per reason plus one `unknown`.

## State

No state; every function is pure.
