# Contract: development report (MG-680, R6-016)

Schema id `midigenesis.r6.development_report.v1`; canonical mg::Json dump (sorted keys). Additive optional fields do
not change the id; a breaking change needs `...v2`. Ticks are absolute at the song's ppq; bars and beats 1-based.

| Field | Type | Meaning |
|---|---|---|
| `schema` | string | `midigenesis.r6.development_report.v1` |
| `track`, `track_id` | string, int | the top-voice track scanned |
| `motif` | object | `notes` (count after highest-per-onset), `start_tick`, `end_tick` |
| `options` | object | `min_fragment_notes`, `onset_tolerance_ticks`, `max_added_per_note`, `stretch_max_den`, `min_stretch`, `max_stretch` (fraction strings), `stretch_tick_tolerance` |
| `occurrences` | array | ordered by `start_tick` |

Occurrence:

| Field | Type | Meaning |
|---|---|---|
| `type` | string | `exact`, `reharmonised`, `transposed`, `augmented`, `diminished`, `re_rhythmed`, `varied`, `fragmented` |
| `source` | bool | true only for the source passage itself |
| `track`, `track_id` | string, int | track |
| `bar`, `beat`, `bar_last` | int | 1-based position of `start_tick` and bar of `end_tick - 1` |
| `start_tick`, `end_tick` | int | occurrence span [start, end) (end = max note end) |
| `semitones` | int | constant pitch shift of the matched notes against the motif |
| `matched_notes`, `motif_notes` | int | motif notes matched / motif size |
| `ratio` | string | augmented/diminished only: stretch as a reduced fraction (`"2/1"`) |
| `added_notes` | int | varied only |
| `kept_notes`, `motif_offset` | int | fragmented only: run length and index of its first motif note |
| `alternatives` | array | candidates that overlapped this occurrence and lost the resolution: `type`, `start_tick`, `end_tick`, `semitones`, `matched_notes` (ordered by start, then type order); empty for most occurrences |

Errors: `development.bad_motif` (motif under 3 or over 64 notes), `development.no_top_voice` (no pitched track).

Mapping used by the test from R6-018 transforms: transpose -> transposed, re_rhythm -> re_rhythmed, ornament -> varied,
reharmonise -> reharmonised, fragment -> fragmented, augment -> augmented; inner_voice out of scope (R6-019).
