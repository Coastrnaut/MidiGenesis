# Contract: planted-transform labels (MG-675, R6-018)

Stable schema of the one planting library of Round 6. Later features (R6-016 development detector, R6-145 construct
levels, R6-094 fault set, R6-020 lab plant command, R6-219 similarity representations) reuse it unchanged; an
incompatible change needs a new schema id (`...v2`), an additive optional field does not.
Machine-readable form: [planted-labels.schema.json](planted-labels.schema.json).

## Conventions

- Ticks are absolute from song start at the song's `ppq`; `start` is the onset tick, `duration` the length in ticks.
- `bar` and `beat` are 1-based (bar 1 beat 1 = tick 0), as `formatPosition` prints them; `bar_last` is the 1-based bar
  of the last tick of the occurrence (end - 1).
- Tracks are named by `track` (track name) and `track_id` (the song's stable track id).
- Fractions are strings (`"3/4"`), never floating point.
- JSON is the canonical mg::Json dump (sorted keys); golden files use indent 1.
- Hashes are lowercase hex sha256 of the canonical JSON dump of the composition (`compositionSha256`).
- Planted notes carry no motif id in the output song (no hint for a detector).

## Label document: `midigenesis.r6.planted_labels.v1`

| Field | Type | Meaning |
|---|---|---|
| `schema` | string | `midigenesis.r6.planted_labels.v1` |
| `generator` | object | `{ "name": "transform_suite", "version": 1 }`; version changes with any grid or algorithm change |
| `song` | string | song id (file stem, e.g. `main-01`) |
| `input_sha256` | string | hash of the input composition |
| `output_sha256` | string | hash of the output composition |
| `transform` | string | one of `transpose`, `re_rhythm`, `ornament`, `inner_voice`, `reharmonise`, `fragment`, `augment` |
| `level` | int | 1..4 |
| `seed` | int | seed used |
| `params` | object | the level's grid values plus seed-chosen details (below) |
| `ppq` | int | ticks per quarter of the song |
| `source` | object | the source passage: `track`, `track_id`, `bar`, `beat`, `bars` (window width 1, 2 or 4), `start_tick`, `end_tick` (max of window end and last note end), `notes[]` (`start`, `duration`, `pitch`, `velocity`) |
| `occurrences` | array | every planted occurrence (one in generator version 1) |
| `changes` | object | every other change made to the song (below); empty arrays when none |

### Occurrence

| Field | Type | Meaning |
|---|---|---|
| `type` | string | the transform name |
| `track`, `track_id` | string, int | track the occurrence was planted into |
| `bar`, `beat` | int | 1-based position of `start_tick` |
| `bar_last` | int | 1-based bar of `end_tick - 1` |
| `start_tick`, `end_tick` | int | the planted window [start, end) |
| `section` | string | label of the section containing `bar` (empty if none) |
| `notes` | array | planted notes: `start`, `duration`, `pitch`, `velocity`, `role` (`motif` or `ornament`) |

### Changes

| Field | Entries |
|---|---|
| `removed_notes` | notes of the target track that overlapped the window and were removed: `track`, `track_id`, `start`, `duration`, `pitch`, `velocity` |
| `chords_replaced` | (reharmonise) chord events of the window after splitting at the window edges: `start`, `duration`, `from`, `to` (symbols), `root_from`, `root_to` (pitch classes) |
| `moved_notes` | (reharmonise) accompaniment notes moved to the new chord: `track`, `track_id`, `start`, `duration`, `velocity`, `pitch_from`, `pitch_to` |

### `params` per transform (grid of generator version 1, the E04 grid)

| Transform | Fields | L1 | L2 | L3 | L4 |
|---|---|---|---|---|---|
| transpose | `semitones` (signed; direction seed-chosen, the other direction when a pitch would leave 0..127) | ±2 | ±4 | ±5 | ±7 |
| re_rhythm | `fraction`, `changed` (IOIs changed), `ioi_set` | 1/4 | 2/4 | 3/4 | 4/4 |
| ornament | `ornaments`, `neighbour_semitones` (2), `grace_ticks` (ppq/4) | 1 | 2 | 3 | 4 |
| inner_voice | `velocity_offset`, `octave_shift` (semitones, multiple of 12) | 0 | -10 | -20 | -30 |
| reharmonise | `root_shift`, `substitution` | 9 relative | 4 mediant | 5 subdominant | 6 tritone |
| fragment | `keep`, `kept_notes`, `offset` (first kept source note index) | 3/4 | 2/3 | 1/2 | 1/3 |
| augment | `factor` | 3/2 | 2 | 5/2 | 3 |

## Planted set file: `midigenesis.r6.planted_set.v1`

One file per frozen song, `tests/r6/transforms/labels/<song>.json`:

| Field | Meaning |
|---|---|
| `schema` | `midigenesis.r6.planted_set.v1` |
| `song` | song id |
| `song_file` | repository path of the MGL song |
| `compile_seed` | 20261203 |
| `seed_list` | `tests/fixtures/r6/main/planted-transform-seeds.json` |
| `input_sha256` | hash of the compiled input |
| `plantings` | 28 entries in seed-list transform order, levels 1..4: a label document (it has `schema`), or for a refusal `{ "status": "refused", "transform", "level", "seed", "error": { "code", "message" } }` (`error` is the diagnostic; no positive exists) |

## Refusal codes

`transform.unknown`, `transform.bad_level`, `transform.no_source`, `transform.no_target`, `transform.no_inner_voice`.

## Verifier

`verifyPlanting(input, output, label)` returns a list of problems (empty = the label agrees with the notes): hash
mismatch, removed note not in input, labelled note missing from output, unlabelled change, source note not in input,
transform relation broken.

## Use in E04: refused plantings (lead decision, 2026-12-05, before any E04 run)

The frozen E04 entry counts 24 songs x 7 transforms x 4 sizes = 672 positives. Generator version 1 plants 670 and
refuses 2 (ornament, level 4, `transform.no_source`; listed with `status: refused` in the songs' golden files). This
reversible lead decision was recorded before any E04 run and before any result was seen:

- Primary analysis: refused plantings are excluded from per-song recall, because no positive exists; the E04 result
  lists the refusals by song.
- Sensitivity analysis: the refusals count as misses (denominator 672).

Both rules are applied from the golden files alone: a planting is a positive if it is a label document and a refusal
if its `status` is `refused`.
