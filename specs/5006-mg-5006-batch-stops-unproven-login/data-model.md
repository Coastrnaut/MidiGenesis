# Data Model: MG-5006

`record.json` of an attempt, one new optional key:

| Key | Value | When |
| --- | --- | --- |
| `stopped_text` | `{"files": ["reply-1.txt", ...]}` | the failure stopped the batch under this feature and the output held text |

`state` is "failed", `class` is "other", `code` is the failure's own code. `reply_sha256` stays empty, so no command takes the text as a song. Older records have no such key and are read as before.

The stream facts in `send_identity` get `unknown_error_class` when the reader met an error class that no rule names, and `error_key` also for an error during the run, an output without a result and no output. Both keys are absent otherwise.

Run codes: `factory.max_budget`, `factory.isolation_void`, `factory.api_key_source`, `factory.model_swap`, `factory.unknown_failure`; state "stopped", exit 5.
