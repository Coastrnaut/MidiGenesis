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

## Strict verdict and witness (decisions 146 and 181, eng-r7-p2)

- `strict` (per scored candidate): verdict, causes, rules_stamp, category, e1_flags, e1_registration, witness; null for
  a guard-first refusal or an error.
- `witness`: id (fingerprint of the pins and every comparator and limit), candidate, parent (with parent_is_O),
  original, reader_sha256, rules_stamp, rule_hashes, margins (per guard, per lane: observed, limit, comparator,
  boundary inclusive|exclusive|count|exact, slack, unit, at_bound, passes, status), guard_status (proven, failed,
  pending, heuristic, missing), binding_guards, binding_kind (failing | least_slack), normalised_slack,
  binding_tolerance, first_unresolved_guard, category, category_basis. Report only.

## Morph batch coverage (MG-3647)

- `coverage` {summary, receipt}: the mg.coverage.receipt/1 of the run, one `setting-N` record per setting built from
  chart-morph's event changes; a setting that failed to apply is `refused` with its reason.
