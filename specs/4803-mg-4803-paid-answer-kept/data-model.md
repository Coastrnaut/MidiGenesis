# Data model

Record: `claude-api/projects/<project key>/calls.jsonl`, schema `mg.studio_api_call/1`, one JSON object per line, append-only.

| Line | Field | Values | Rule |
|---|---|---|---|
| open | `unsaved_song` | `true`; absent otherwise | the song had no folder when the request was sent (FR-013) |
| close | `answer` | `arrived`, `none` | `arrived` when any text came (FR-001); absent = earlier version (FR-009) |
| answer (new) | `schema`, `event` = `answer` | | |
| | `call`, `id` | as in the open line | |
| | `way` | `in_song`, `file`, `dropped`, `told` | FR-002, FR-006 |
| | `at` | milliseconds since 1970 | |

**Answer not kept** = a call with an open line, no answer line, and either a closing line with `answer` = `arrived` or
no closing line, `answers_recorded` in its open line (written by this version on) and a booked charge in its journal. Order in the file
does not matter. Shown fields: open line's `at`, `model`, `key_label`, `mock`; closing line's `cost_micros` (null = unknown).

States of one answer: arrived → (`in_song` | `file` | `dropped`) → never named; arrived → stop → named → OK → `told`.
