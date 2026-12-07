# Data model: MG-909

## Recorded listing line (`recorded/index.jsonl`, one canonical JSON line per studio call)

| field | type | rule |
|---|---|---|
| run_id | string | name of the run's songs folder |
| call | int | 1-based studio call number (Context.calls) |
| seq | int | attempt-log seq of the call line |
| path | string | `recorded/call-NNNN.json`, relative to the run folder |
| sha256 | string | of the file bytes (stdout, possibly empty) |
| program, config | string | as in the attempt line |
| argv | array of string | [program, "studio", *shortened args] (attempt line `args`) |
| exit | int or "timeout" | as in the attempt line |

## Manifest block `recorded_inputs`

| field | type |
|---|---|
| run_id | string |
| index | "recorded/index.jsonl" or null when no call was made |
| index_sha256 | string or null |
| count | int (equals `studio_calls`) |

## Technical-failure attempt line

`{kind: "technical_failure", source: "recorded_input", path, reason}`, reason one of `recorded.no_manifest`,
`recorded.unlisted`, `recorded.other_run`, `recorded.missing`, `recorded.hash_mismatch`.

## Call-log difference

`{position, kind: extra|missing|reordered|changed, expected, actual}` (calls as {program, config, argv}); reordered
when the call at the position appears later in the other list, changed otherwise.
