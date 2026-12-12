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
| mock_fail_window, target, tool_subset | string or null | as given |
| guard_families_sha256 | string or null | 64 lower-case hex |
| effort | string | as given, `null` when absent |
| check_draft, rich_tools, no_think, mock | string | `yes` or `no` |
| mock_script | string or null | the script name in mock mode |
| song_cap_usd | string or null | 6 fraction digits |
| share | string or null | share name |
| budget_profile_sha256, brief_sha256 | string or null | 64 lower-case hex |
| system_suffix_sha256 | string | sha256 of the suffix bytes (empty suffix included) |

Order of comparison is the table order; the first differing field names the refusal. No path, key or prompt text.

## Fullsong record additions (`result.json`)

`generation`: `status` (`completed`|`partial`|`failed`), `provider_calls` (int), `tool_calls` (int), `usage`
{`input`,`output`,`cache_write`,`cache_read`,`reasoning`} (ints), `replayed` (int), `uncertain` (int), `error`
(string, absent on completed).
`final`: `revision` (int or null), `score_hash` (string or null), `metrics` (object), `song_kept` (bool),
`songs_folder` (string, relative to the songs root).

## Kept song

`<songs root>/<experiment>/<run utc>/songs/<variant>/<unit>_s0.mid` (+ `.mgproj`, `.mgl`), one row in
`songs/index.csv` (file, kind, experiment, arm, unit, seed, model, sha256, command).

## State: checkpoint file

empty/new --(write settings, flush)--> settings-only --(dispatch/answer/failed lines)--> in progress.
Any open of an existing file: settings match → replay; mismatch/missing/invalid → refuse, file unchanged.
