# Data model: MG-1220

## Lane protocol (text)
Line `backend_switch: cli` (every lane) or `backend_switch: cli lanes=A,B` (named lanes).

## Lane log (append-only text)
| Line | Meaning |
|---|---|
| `protocol_sha256 <64 hex>` | protocol fixed; must come before the refusal |
| `spend_refusal cell=<id> attempt=1 key_label=<k> last_key=yes|no` | a spend refusal |
| `rate_limit cell=<id> ...` | a 429; never switches |
| `backend_switch lane=<L> from=api to=cli cell=<id> refused_attempt=1 rerun_attempt=2 key_label=<k> protocol_sha256=<hex> utc=<t>` | written by announce |
| `cli_cell_guard lane=<L> weekly_start=<p> weekly_now=<p> utc=<t>` | written by guard |

## Lane cell specification (`mg.evidence.lane_cell/1`, JSON)
`cell_id` (string), `row` (int), `brief_id` (string), `seed` (int), `settings` (object), `order` (int), `attempt` (int),
`backend` (`api`|`cli`), `mock` (bool). Attempt 2 adds `rerun_of_attempt` 1, `attempt1_log` {`path`, `sha256`},
`switch` {`lane`, `reason` `spend_refusal`, `key_label`, `protocol_sha256`, `utc`}, `rerun_args`.

## Switch marker (`backend-switched.txt`)
`lane=<L> utc=<t> cell=<id> reason=spend_refusal protocol_sha256=<hex>`

State: lane `api` -> (announce) -> `cli` (marker present); no transition back.
