# Data model: Semantic merge check (MG-745)

## SemanticFinding (JSON `semantic[]`)
| field | type | rule |
|---|---|---|
| kind | string | register_collision, parallel_fifths, parallel_octaves, chord_fit_drop |
| rule | string | metric.voice.crossing, metric.voice.parallel_fifths, metric.voice.parallel_octaves_unisons, analysis.chord_fit |
| key | string | `semantic:<kind>:<tick>:<id>+<id>` |
| tick, bar, beat | int, int (1-based), number | location |
| tracks | int[] | stable track ids, ascending |
| track_names | string[] | same order |
| evidence | object | checker witness, or {before, after, threshold} |

## MergeCommitOptions
acceptSemantic: bool, default false.

## State
staged -> (conflicts?) refused ws.merge.conflicts -> (semantic and not accepted?) refused ws.merge.semantic -> stored
(scope records acceptance when findings were accepted).
