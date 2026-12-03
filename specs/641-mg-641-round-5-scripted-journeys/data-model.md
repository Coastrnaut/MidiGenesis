# Data model: Round 5 journey record (`mg.round5.journey/1`)

One record per journey, written as canonical JSON (sorted keys, 2-space indent, LF, trailing newline).

| field | type | rule |
|-------|------|------|
| `schema` | string | `mg.round5.journey/1` |
| `journey` | string | journey id (`song_claude_mock`, ...) |
| `story` | string | `US1`..`US4` |
| `title` | string | one line |
| `evidence_class` | string | always `scripted-mock` |
| `mock` | bool | always true |
| `counts_as_real` | bool | always false |
| `stages` | string[] | subset of the 8 stage names, in journey order |
| `steps` | Step[] | in execution order, non-empty |
| `regenerate` | string | the command that rewrites this oracle |

Stage names: `brief_to_plan`, `lint`, `compile`, `metrics`, `critique`, `revision`, `album_sequencing`, `export`.

## Step

| field | type | rule |
|-------|------|------|
| `n` | int | 1-based position |
| `stage` | string | one of the stage names, or `approval` / `guard` |
| `name` | string | unique in the journey |
| `surface` | string | `planner` \| `flow` \| `mcp` \| `critic` \| `workspace` \| `album` \| `cli` |
| `actor` | string | `mock-model` \| `scripted-client` \| `person-simulated` \| `system` |
| `status` | string | `ok` \| `refused` \| `proposed` \| `refused_kept` \| `provider_failed` \| `offline_fallback` \| ... |
| `obs` | object | step observations (codes, counts, hashes, rounded metric values) |
| `provider` | object? | present when a provider answered: `{name, kind, mock}`; `mock` must be true |

## State rules

- A provider-backed step without `provider.mock == true` fails the journey (and the checker).
- Refusal steps record the code and `unchanged: true` (store or album token compared before/after).
- The union of `stages` across all oracles covers all 8 stage names.
