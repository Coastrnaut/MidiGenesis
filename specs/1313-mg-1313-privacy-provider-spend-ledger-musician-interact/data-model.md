# Data model

Resume record of a stopped run (`params`), one optional field:

| Field | Type | Rule | When it is missing |
|---|---|---|---|
| `role_limits` | object: role id to `{offline, reason, requests, output_tokens}` | `reason` is one of `set_offline`, `no_requests`, `other_ai`, `other_model` (then with `saved_model` and `run_model`), `handed_offline`, or empty; requests -1 (nothing saved) or 0 to 20; output_tokens 0 (role's own value) or 256 to 32,768 | no role settings from the start |

An older program ignores the field; it would then resume without it. The guide names this. The total of a run (`output_tokens`) is MG-4589.

Session record: `offline_roles` of MG-4735, `{role, reason}`, unchanged. A role that is offline by setting is in it from the start of the run, with the text "set to offline", "0 requests saved", "saved with another AI" or
"its tasks were handed to offline".
