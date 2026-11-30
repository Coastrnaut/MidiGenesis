# Data Model: MG-254 Advanced generator composition

## Pipeline (document `midigenesis.pipeline`, version 1)

| Field | Type | Rule |
|---|---|---|
| schema | string | exactly `midigenesis.pipeline` |
| version | int | exactly 1 |
| seed | uint64 | default 1; CLI `--seed` overrides |
| startBar | int | 0..1023 |
| bars | int | 1..64 |
| stages | array of Stage | 1..32 |
| outputs | array of Output | 0..16 |

## Stage

| Field | Applies to | Rule |
|---|---|---|
| id | all | `[a-z0-9_]{1,32}`, unique; names the produced layer |
| op | all | generate, transform, follow, rhythm_pitch, merge |
| strategy, role, low, high, params | generate | known & enabled strategy; role in strategy roles (default: first role); 0 <= low < high <= 127 (default by role); params validated by the registry |
| input, transforms | transform | earlier layer; 0..8 transforms |
| input, role, low, high, every | follow | pitched source; every 1..8 beats; range like generate |
| rhythm, pitch | rhythm_pitch | earlier layers; pitch layer pitched (an empty pitch layer gives an empty layer, noted in provenance) |
| inputs | merge | 1..8 earlier layers of one type |

## Transform

`name` + numeric args (`axis`, `semitones`, `steps`, `factor`, `interval`, `repetitions`, `grid`, `amount`, `scale`,
`offset`, `octaves`, `low`, `high`) or a text arg (`groove` name, `articulation` name). Unknown args are refused.

## Layer

`id`, `type` (pitched | percussion), `role`, `notes` (ids 0, sorted by start then pitch).

## StageRecord (provenance)

`stage, op, strategy, strategyVersion, params, stream, inputs, notesIn, notesOut, skipped, fingerprint, note`.

## PipelineResult

`layers` (stage order), `records` (stage order), `fingerprint` (SHA-256 of the ordered record fingerprints).

## Output and ApplyReport

Output: `layer`, `role`, optional `track` (stable id). ApplyReport per output: target track id, created flag,
notesRemoved, notesAdded, droppedOutside, clipped.

## State transitions

parse -> validate (whole document) -> run (stage order) -> optional apply (copy -> all outputs -> commit). Any
error stops the transition with no partial output.
