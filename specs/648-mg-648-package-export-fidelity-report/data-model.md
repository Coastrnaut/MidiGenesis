# Data model: export report (MG-648)

## ExportDrop (one export difference)

| Field | Type | Rule |
|---|---|---|
| target | string | `full_composition.mid`, `variations/<name>.mid` or `score.musicxml` |
| kind | string | one of the kinds in the contract |
| disposition | string | `dropped`, `changed` or `fixed` (`fixed` only for `same_pitch_overlap`) |
| track | int or null | 0-based track index; null for song-level items (tempo, key) |
| trackName | string | track name (role name when empty); empty for song-level items |
| tick | int or null | tick of the difference; null for per-track category items |
| pitch | int or null | MIDI pitch for note items; null otherwise |
| detail | string | human-readable, deterministic text |

## ExportDropReport

| Field | Type | Rule |
|---|---|---|
| schema | string | `midigenesis.export_report` |
| version | int | 1 |
| items | ExportDrop[] | sorted by (target, track, tick, pitch, kind, detail); null sorts as -1 |
| counts | object | kind -> number of items of that kind; only kinds present |
| total | int | number of items; equals the sum of counts |
| musicxmlStructure | object | `checked` (bool), `issues` (string[]) |

Lifecycle: built once per export, written once, never edited. Two exports of the same song give equal bytes.
