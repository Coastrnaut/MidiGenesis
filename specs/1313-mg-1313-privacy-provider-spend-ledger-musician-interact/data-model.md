# Data model

Resume record of a stopped run (`params`), two optional fields:

| Field | Type | Rule | When it is missing |
|---|---|---|---|
| `output_tokens` | integer | 0 to 65,536; another value: the record is not offered for resuming, as with other unreadable records | 8,192 |
| `role_limits` | object: role id to `{offline, reason, requests, output_tokens}` | `reason` is one of `set_offline`, `no_requests`, `other_ai`; requests 0 to 20; output_tokens 0 (role default) or 256 to 32,768 | no role settings |

An older program ignores both fields; it would then resume without them. The guide names this.
