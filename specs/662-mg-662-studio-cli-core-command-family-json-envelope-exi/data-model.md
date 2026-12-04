# Data model: Studio CLI core (MG-662)

## Request envelope
| Field | Type | Rule |
|---|---|---|
| schema | string, optional | must equal `mg.studio.cli/1` when present (else studio.parse.schema, exit 4) |
| command | string | registered command words (`info`, `snapshot`, `do`); unknown -> studio.usage.unknown_command, exit 2 |
| params | object, optional | command parameters; non-object -> studio.parse.params, exit 4 |
| base_revision | string, optional | must equal the head revision id of the addressed branch, else ws.service.stale, exit 7 |

## Response envelope
| Field | Type | Rule |
|---|---|---|
| schema | const `mg.studio.cli/1` | always |
| command | string or null | resolved command words, null when unresolved |
| ok | boolean | |
| result | object | only when ok; verdicts in `result.outcome` |
| error | object {code, message} | only when not ok |
| revision | string or null | head revision id of the addressed branch after the command |
| content_hash | string or null | envelope hash of that head |
| warnings | array of strings | |
| dry_run | boolean | |

## Exit-code row
`{code: 0..10, key, meaning}` per binary: legacy (0, 2-6), workspace (0, 2-7), studio (0-10); same code -> same key.

## Command registration row
`{name, summary, writes(params), needsPersistentStore, exitCodes[], handler}`; validation: unique non-empty name, codes in table, codes include 0, 1, 2.

## State
Stateless between runs in `--input` mode; `--project` mode reads/writes the persistent workspace through WorkspaceService only.
