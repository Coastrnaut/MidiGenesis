# Data model: MG-740

## Volatile list `mg.r6.volatile/1` (scripts/experiments/studio_volatile.json)
`schema`, `version`, `record_fields` [names], `json_keys` [names], `path_anchors` [anchor tokens]. Frozen: a change
is a new version and a new MG id.

## Replay report `mg.r6.operator.replay/1` (<fresh>/replay-report.json)
| field | meaning |
|---|---|
| `session`, `chain_head` | the replayed session and its verified head |
| `build` | recorded vs replaying identity per program; `cross_build` (bool) |
| `inputs` | [{path, sha256}] operator-placed scratch inputs copied into the fresh scratch |
| `steps` | [{seq, template, command (words or null), verdict identical|mismatch|refused, field, recorded, replayed, volatile_only [fields], script_replay {exit, outcome} or null}] |
| `rejections` | [{seq, code, replayed_code, verdict identical|mismatch|withheld}] |
| `outcome` | `replayed` or `replay_mismatch`; `first_mismatch` seq or null |
| `identity_evidence` | true only for `replayed` on the same build |

## Sidecars in the session folder (local, not chained)
- `blobs/<sha256>`: stdout bytes of each child.
- `rejected.jsonl`: {`record_sha256`, `verb`, `argv` (anchored)} per non-secret rejected request.
