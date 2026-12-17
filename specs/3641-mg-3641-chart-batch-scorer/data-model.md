# Data Model: MG-3641

## Batch input `mg.suggest.score_batch.input/1`

| Field | Type | Rule |
|-------|------|------|
| schema | string | exactly `mg.suggest.score_batch.input/1` |
| dialect | string | `funk` or `industrial` |
| weights | string | a known weight profile |
| lead | string | a lane code of the dialect |
| title | string | optional; the title MG-3608 receipts are looked up by (accept.py batch only) |
| original | object | `{source, midi}`; each a path or `{path, sha256}` |
| candidates | array | 1..4096 of `{id, source, midi}`; ids non-empty and unique |

Paths are relative to the batch file. Input order is kept in the report.

## Scorer report `mg.suggest.score_batch/1`

| Field | Type | Meaning |
|-------|------|---------|
| schema, dialect, weights, lead | string | echo of the input |
| reader | object | `reviewReader` of this program (executable_sha256) |
| original | row | O's row (no `e1`) |
| candidates | array of row | in input order |
| counts | object | `{candidates, scored, error}` |
| elapsed_seconds | number | wall time of the whole batch |

Row: `id`, `status` (`scored` or `error`), `reason` (null or text), `suggest` (object or null), `analysis` (object or
null), `e1` (candidates only: `{term, candidate, original, delta}`; values numbers or `"unknown"`).

## Acceptance batch report `mg.accept.batch/1`

| Field | Type | Meaning |
|-------|------|---------|
| schema | string | `mg.accept.batch/1` |
| rules_stamp | string | as single acceptance (HD1 only while every sound rule blocks) |
| mode | string | `score-all` or `guard-first` |
| reader_sha256 | string | sha256 of midigenesis.exe |
| original | object | `{source, midi}` sha256 values and O's scores |
| scorer_starts, probe_starts | integer | program starts (FR-005) |
| elapsed_seconds | number | wall time |
| candidates | array | records below, input order |

Record: `id`, `status` (`scored`, `refused`, `error`), `reason`, `hashes`, `guards` (eight `{verdict, codes}`),
`refused_by`, `register`, `harmony_drift`, `legato`, `lengths`, `silent` (as single acceptance), `scores`, `v1_terms`,
`chart_v2`, `e1` (null when not scored).
