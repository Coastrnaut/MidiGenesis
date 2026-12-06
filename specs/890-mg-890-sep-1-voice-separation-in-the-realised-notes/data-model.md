# Data model: MG-890

## VoiceSeparation (cadence checker option)

| value | meaning | report |
|---|---|---|
| none (default) | MG-753 behaviour; FR-018 diagnostic scope for overlapping tracks | byte-identical to before; no new field |
| `sep/1` | theory v2 V7 separation before any reading | `voice_separation: "sep/1"`, `separated_tracks` |

Independent of `QuantisationGuard` (MG-885). The seam metrics use {guard V2, separation sep/1}.

## Line

| field | rule |
|---|---|
| source track | composition track index of the separated track |
| k | 1-based rank by pitch (highest first) among the track's positive-duration notes sounding at the note's onset; equal pitches by note-list order |
| name | `<track name>.<k>` |
| notes | the notes assigned k, sorted by onset; each ends at min(own end, next onset in the line) |
| position | in the voice order, in place of the source track, line 1 first |

A track is separated only when two of its positive-duration notes overlap in time. Percussion tracks are never voice
tracks (R30).

## Report fields (both modes, only with sep/1)

| field | type | value |
|---|---|---|
| `voice_separation` | string | `"sep/1"` |
| `separated_tracks` | int array | source track indexes split, ascending (empty when none overlap) |
| `voices` | string array | voice names in order, lines as `<track>.<k>` |
| `polyphonic_tracks` | int array | empty |
| `scope_flags` | string array | never contains `diagnostic_polyphonic` |
| `scope` | string | `declared_voices` or `monophonic_tracks`, or `diagnostic_unquantised` by the guard |

## Finding evidence (only with sep/1)

| field | rule |
|---|---|
| `separation` | `"sep/1"` when the highest or the lowest voice is a line |
| `composition_tracks` | [source track of highest voice, source track of lowest voice] when the highest or lowest voice is a line; otherwise as MG-753 |

`tracks` keeps MG-753's meaning: positions in the voice order used ([0, n - 1]), here the separated order.

## Seam report (mg.seam_report/2, additive)

| field | value |
|---|---|
| `cadence_voice_separation` | `"sep/1"` |
| `cadence_quantisation_guard` | `"v2_onset_pre1"` (MG-885, unchanged) |
| `cadence_theory` | `"v1"` (unchanged) |

## Deviation 3 entry (seam-metrics.frozen.json)

See contracts/seam-deviation-3.md. Fields: `date`, `recorded_utc`, `reason`, `old`, `new`, `e17_reference`,
`approved_by`, then (final commit) `code` (nine files) and `fixture_reports_sha256`.

State: absent -> recorded (approval, no code map; code unchanged) -> complete (code map and fixture hash). No other
field changes between the two commits.
