# Data Model: MG-5006

`record.json` of an attempt, one new optional key:

| Key | Value | When |
| --- | --- | --- |
| `stopped_text` | `{"files": ["reply-1.txt", ...]}` | the failure stopped the batch under this feature and the output held text |

`state` is "failed", `class` is "other", `code` is the failure's own code. `reply_sha256` stays empty, so no command takes the text as a song. `failure.http_status` holds the HTTP status of a failure that has one (ruling 524 decides by it). Older records have no such key and are read as before.

`recovery.json` of an attempt whose program ended before the outcome (FR-013): `state` "failed", `class` "other", `code`, `failure` {`code`, `message`}, `stopped_text` as above, `auth_source` "api_key" when the answer named one (never its name), `output_unreadable` true when `stream.jsonl` is there and can't be read, `spend` "unknown_at_bound". `events.log` gets a line `recovered` with the state and the code. A fault counts as told once a `runner_end` line stands behind the last line of that attempt (the end of a runner that another one replaced does not count). `status.json` gets the message before `events.log` gets the `stop` and `runner_end` lines.

The stream facts in `send_identity` get `unknown_error_class` when the reader met an error class that no rule names, and `error_key` also for an error during the run, an output without a result and no output. Both keys are absent otherwise.

Run codes: `factory.max_budget`, `factory.isolation_void`, `factory.api_key_source`, `factory.model_swap`, `factory.unknown_failure`; state "stopped", exit 5.
