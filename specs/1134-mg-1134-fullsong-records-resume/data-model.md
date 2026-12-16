# Data Model: FS-C fullsong records and resume

## Settings line (first checkpoint line)

| field | type | rule |
|---|---|---|
| event | string | `settings` |
| schema | string | `mg.fullsong_checkpoint/1` |
| provider | string | `claude` or `local` |
| model | string | the run's model id |
| variant | string | `plan_only`, `tool_use` or `offline` |
| windows | string | the selection text as given (`all`, `first-window-per-track`, `keys:...`) |
| repairs, critique, workers, max_tokens, timeout, tool_turns, request_bytes, tool_result_bytes | string | decimal integer (absent option: its default) |
| target, tool_subset | string or null | as given |
| loop_turn_budget, cell_time_cap | string or null | as given |
| brief_id, seed | string or null | as given (MG-1133) |
| guard_families_sha256 | string or null | 64 lower-case hex |
| effort | string or null | the setting sent (`low` for Claude when the option is absent), `null` for the provider default |
| check_draft, rich_tools, no_think, mock | string | `yes` or `no` |
| song_cap_usd | string or null | 6 fraction digits |
| share | string or null | share name |
| budget_profile_sha256, brief_sha256 | string or null | 64 lower-case hex |
| system_suffix_sha256 | string | sha256 of the suffix bytes (empty suffix included) |

Order of comparison is the order of spec FR-001; the first differing field names the refusal. No path, key or prompt
text. The mock script is left out (FR-001). `request_bytes`, `tool_result_bytes` and `guard_families_sha256` are null
without the GEN route.

## Fullsong record additions (`result.json`)

`generation`: `status` (`completed`|`partial`|`failed`), `provider_calls` (int), `tool_calls` (int), `usage`
{`reported` (bool), `input_tokens`, `output_tokens`, `cache_creation_tokens`, `cache_read_tokens`, `reasoning_tokens`
(ints)}, `effort` (string), `latency_ms` {`total`, `max`} (ints), `truncated` (int), `replayed` (int), `uncertain` (int),
`error` (string, absent on completed unless the kept song could not be written).
`final`: `revision` (string or null), `score_hash` (string or null), `metrics` (object), `song_kept` (bool),
`songs_folder` (string, relative to the songs root), and when kept `song_file` (relative to the songs root) and
`song_sha256`.
`cell_id` (string). `window_outcomes`: list of {`window`, `index`, `route`, `status`, `class`, `attempts`, `tool_calls`,
`notes_added`}. `pause` (only with `--pause-file`): {`paused` (bool), `restart_window` (string or null), `windows_done`
(int)}. `records`: {`folder`, `manifest_sha256`, `unattributed_notes`} or {`error`}.

Window class, first rule that fits:

| class | when |
|---|---|
| `accepted` | the batch merged the window's result |
| `conflict` | an earlier window already holds the same cells |
| `paused` | failure code `real.paused` |
| `uncertain` | `real.uncertain` (an earlier process dispatched it), or the connection was lost after the dispatch |
| `empty_timeout` | the last request timed out and no answer text arrived |
| `truncated` | `response.truncated` or `tool.truncated` |
| `refused` | the model declined |
| `loop_limit` | `tool.loop_limit` or `tool.final_turn_invalid` |
| `not_sent` | any refusal before the transport (halt, cap, gate, deadline) |
| `rejected_answer` | an answer arrived but did not pass the checks after the repairs |
| `provider_error` | any other provider failure |

## Kept song

`<songs root>/<experiment>/<run utc>/songs/<variant>/<unit>_s0.mid` (+ `.mgproj`, `.mgl` with the accepted
answers, and `.records.json`, a copy of the records manifest); `<variant>-cli` on the CLI backend. One row per file in
`songs/index.csv` (file, kind, experiment, arm, unit, seed, model, sha256, command).

## State: checkpoint file

empty/new --(write settings, flush)--> settings-only --(dispatch/answer/failed lines)--> in progress.
Any open of an existing file: settings match → replay; mismatch/missing/invalid → refuse, file unchanged.
A line that cannot be read counts as a dispatch without an answer (FR-019). A dispatch line is on disk before its request
is sent; a line always starts on a new line.

## Tool-result log (`<run>/tool-results.jsonl`)

One JSON object per line, in call order; `kind` is `tool_result` (below) or `gen_receipt` (MG-1147 data-model.md).

| field | type | rule |
|---|---|---|
| kind | string | `tool_result` |
| order | int | 1-based call order in the run |
| cell | string | `<experiment>/<unit>/s<seed>/<arm>` |
| window | string | window key |
| attempt | int | 0 = first answer, then one per repair |
| tool, call_id, result_id | string | `call_id` = `call-<order>`; `result_id` = `res-<order>` |
| args | string | canonical JSON of the arguments |
| args_sha256, handler_digest | string | 64 lower-case hex (`handler_digest` empty when the tool names no handler) |
| outcome | string | `delivered` or `refused` |
| refusal_code | string | refused only: the first word of the error text when it looks like a code, else `tool.error` |
| output_sha256, output_bytes, output_kept | string, int, string | delivered only; kept = at most 4096 bytes, cut on a UTF-8 boundary |
| notes | list | delivered only: `[role, on, off, pitch, velocity]` of every note object in the result's `add` or `notes` list; a note without a track takes the window's role |

## Records folder (`<run>/records/`), read by MG-1149

| file | content |
|---|---|
| `song.json` | `song_id` (the cell), `arm` (`GEN`, `P+` or the variant), `division`, `end_tick`, `tick_rounding` 1, `windows` [{`window` (1-based), `key`, `start_tick`, `end_tick`, `route`}], `roles` {role: {`track`, `channel` 0-15}} |
| `run.json` | `run_label` (`real`, `mock` or `offline`), `binary_identity` (sha256 of the running program, read at the start), `actual_run_label`, `actual_binary_identity` (read again at the end), `events` [] |
| `answers.jsonl` | one line per attempt that got an answer: `window`, `window_key`, `request_id`, `attempt` (1-based), `bytes_file`, `response_sha256`, `accepted`, `answer_source` (`provider` or `checkpoint`), `issues` [codes] |
| `answers/<window>-<attempt>.txt` | the answer text as received |
| `wire.jsonl` | one line per request (one per tool loop on the CLI backend): `request_id`, `window`, `window_key`, `success`, `response_sha256`, `stop_reason`, `usage` {`input_tokens`, `output_tokens`}, `wall_ms`, `source`, `failure_code` |
| `receipts.jsonl` | one line per delivered tool result: `result_id`, `tool`, `args_sha256`, `handler_digest`, `result_sha256`, `delivered_before_answer`, `song_id`, `arm`, `window`, `attempt`, `revision`, `draft_state` (`current`, or `stale` when its attempt was not the accepted one), `notes` |
| `native.jsonl` | one line per engine window: `kind` `offline_window`, `announced` true, `window`, `notes` |
| `snapshot.jsonl` | the skeleton's notes (`note`); empty for this route |
| `supersede.jsonl` | supersession records; empty for this route (no kept song contains a replaced note) |
| `merged.jsonl` | one line per note of the final draft before export: `note`, `transforms` [] |
| `sidecar.jsonl` | one line per exported note: `note_id` (`<track index>:<note id>`), `origin`, `cause_ref` (request id, result id or `offline:<window key>`), `transform_chain`, `parent_note_id` "", `multiplicity_index` (0-based among identical tuples), `state` `current`, `binary_identity`, `run_label`, `tuple` [role, channel, track, on, off, pitch, velocity] |
| `song.mid` | the kept song's bytes |
| `manifest.json` | schema `mg.fullsong_records/1`, `cell_id`, `model`, `files` [{`path`, `bytes`, `sha256`}] sorted by path, `kept_song` {`path`, `sha256`} |

A role is the track's part of the window key (`piano` in `piano@1-8`). Two tracks with the same key part get `-2`, `-3`.

## Usage row (`<run>/usage.tsv`), read by MG-1153

Header and 14 tab-separated columns exactly as in MG-1153 data-model.md "Usage row".

| column | value |
|---|---|
| request_id | the wire log's dispatch id (unique across processes) |
| lane | the experiment name |
| bound_version | `wire-worst/1` |
| e_micro_usd | the worst case reserved before the send |
| input, cache_read, cache_write_5m, cache_write_1h, output | reported tokens; `cache_write_5m` = cache writes minus the 1-hour share |
| size_tier | `standard`, or `long_context` above 200 000 reported input tokens (cached tokens included) |
| service_tier | as reported (`standard`, `priority`, `batch`) |
| priority_tier, batch_tier | `priority` / `batch` when that is the service tier, else `none` |
| fees | `none` |

A request that a stopped process left outstanding gets its row when the next run starts in the same folder.
Without reported usage every column from `input` on is `-`. Without a reported service tier the three tier columns are
`-`, which MG-1153 refuses as partial usage.

## Pause line (checkpoint)

`{"event":"paused","key":<window key>,"utc":...}`. Readers skip it on a resume.

## Cell list and summary (`fullsong-summary`)

Cell list: one line per planned cell, `cell<TAB>route<TAB>run folder`, `#` comments allowed, cells unique, folders relative
to the list. Summary schema `mg.fullsong_summary/1`: `cells` [{`cell`, `route`, `status`, `error`, `model`, `effort`,
`song_kept`, `windows` {`complete`, `missing`}, `check`, `check_detail`}], `routes` {route: {`planned`, `run`, `completed`,
`qualified`, `completion_rate`, `qualification_rate`}}, `unrun` (int), `check_failures` (int).
