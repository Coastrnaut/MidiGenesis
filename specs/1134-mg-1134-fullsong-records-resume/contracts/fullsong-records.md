# Contract: fullsong records and resume (`real_validation fullsong`)

## Checkpoint settings refusals (exit 2, before any chain, ledger, workspace or song file is touched)

| code | when |
|---|---|
| `real.checkpoint_settings_mismatch` | a recorded setting differs; the message names the first differing field |
| `real.checkpoint_settings_missing` | the file has content but no settings line first; the message says to start again with a new checkpoint file and that the old one stays as it is |
| `real.checkpoint_settings_invalid` | the first line is torn or unreadable, or a second settings line exists |

The checkpoint file is byte-unchanged on every refusal.

## Write failures and the start check (exit 3)

| code | when |
|---|---|
| `real.record_write` | a record could not be written. Before a send: nothing was sent. After an answer: the other files were still tried and no further request was sent. The message names each file |
| `budget.records_disagree` | at the start, the spend file and its budget journal give different sums; the message gives both, nothing is changed |

A paid run (Claude API, not mock) without `--checkpoint` is refused with exit 2. An unreadable checkpoint line counts as a
request that may have been sent (`real.uncertain`).

## Kill hook

`--kill-send N --kill-ms M` is a fullsong option only with `--mock yes` and `--checkpoint` (exit 2 otherwise,
`real.option_conflict`). M = 0: stop after answer N is saved. M > 0: stop M ms after dispatch N is recorded.

## Pause file

`--pause-file PATH` needs `--checkpoint` and the API backend (exit 2 otherwise, `real.option_conflict`). A pause ends the
run with exit 3, `generation.error` = `real.paused`.

## Record

`result.json` gains `generation` and `final` (data-model.md); stop codes in `generation.error`: `real.song_cap`,
`budget.credit_gate`, `real.uncertain`, `real.paused`, the wire guard's halt reason, `real.record_write`, or the first
failed window's code. Exit 3 when a song or its records could not be written. All earlier fields unchanged.

## Files other features read

| file | reader | what it relies on |
|---|---|---|
| `<run>/tool-results.jsonl` | MG-1147 | one shared writer, row kinds, the 4096-byte retention rule, `cell` |
| `<run>/records/` | MG-1149 | file and field names of its `contracts/q10-input-records.md` |
| `<run>/usage.tsv` | MG-1153 | the 14 columns, `e_micro_usd`, `-` for a value not reported |

No field was renamed, so MG-1149's "MG-1134 field map" needs three entries only: the windows are in `song.json`, the
answers file is `answers/<window>-<attempt>.txt`, and the answer text is a role-result document rather than the checker's
own answer language.

## `fullsong-summary --cells FILE --out FILE [--songs-root DIR]`

Reads only the listed run folders, writes only `--out`. Exit 0, 2 (bad option or list, `real.cell_list_invalid`), 4 (the
output cannot be written), 5 (a file check failed; the report is written). A bad list names its line and writes nothing. With `--songs-root` the kept song is checked as
well as the folder's own copy.

## Tests

| CTest | slot | covers |
|---|---|---|
| `fullsong.fsc_resume` | resume | US1, FR-001..FR-003, FR-008a (kill hook) |
| `fullsong.fsc_result_fields` | result_fields | US2, FR-004, FR-005 |
| `fullsong.fsc_kept_song` | kept_song | US3, FR-006, FR-007 |
| `core.fullsong_records` | (core program) | FR-010..FR-014, FR-016 (classes), FR-017 on planted inputs |
| `fullsong.fsc_tool_log` | tool_log | US5, FR-010 |
| `fullsong.fsc_lineage` | lineage | US6, FR-011..FR-013 |
| `fullsong.fsc_usage_rows` | usage_rows | US7, FR-014 |
| `fullsong.fsc_pause` | pause | US8, FR-015 |
| `fullsong.fsc_summary` | summary | US9, FR-016..FR-018 |
| `fullsong.fsc_write_failures` | write_failures | FR-019, FR-020, FR-023: planted write failures per file, renamed result |
| `fullsong.fsc_start_check` | start_check | FR-019 cut-off checkpoint lines, FR-021 the start check |
| `fullsong.fsc_qualify_mock` | qualify_mock | US4 mock, FR-008 |
| `fullsong.fsc_qualify_local` | qualify_local | US4 local, FR-008 (skip 77 unless `MG1134_LOCAL_QUALIFY=1` and a loopback server answers) |

## Ledger acceptance added to MG-1134

| item | covered by |
|---|---|
| actual effort with latency and truncation; recovery keeps finished units | FR-004 (`effort`, `latency_ms`, `truncated`), FR-003 |
| batch summary with `unrun` rows; rates per route | FR-017 |
| export redone from the retained answer; rebuilt from accepted events | FR-018 |
| pause with receipt and restart point; marker sends nothing until removed | FR-015 |
| verify notices a changed `.mid` byte; rows carry the model | FR-013, FR-017 |
| manifest beside the kept files | FR-006, FR-013 |
| per-window complete or missing with note counts | FR-016 |
| last completed step saved; empty timeout apart from rejection | FR-003, FR-016 |
