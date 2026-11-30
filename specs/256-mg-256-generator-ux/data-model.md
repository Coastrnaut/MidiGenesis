# Data Model: MG-256 Generator UX

## StrategyQuery

| Field | Rule |
|---|---|
| text | free text; words split on whitespace; each must occur (case-insensitive) in id, name, category, description or provenance |
| category | exact category or empty |
| role | optional; strategy must declare it |
| seedPolicy | optional: open, limited, independent |
| includeDisabled | default false |

## PreviewRequest

| Field | Rule |
|---|---|
| strategy | registered, enabled |
| params | names and ranges validated by the pipeline (`pipeline.bad_param`) |
| seed | uint64 (pinned seed when absent in the CLI and a pin exists, else 1) |
| role | optional; must be one of the strategy's roles (default: first role) |
| startBar | 0..1023 |
| bars | 1..64 |

The apply target (new track, first track of the role, or an existing track id) is chosen in the studio at apply
time and passed as the pipeline output binding; it is not part of the preview request.

## StrategyPreview

`pipeline` (one stage `preview`), `result` (MG-254 provenance), `notes`, `role`, `type`, `fingerprint`.

## Pins (`midigenesis.pins` v1)

`{"schema":"midigenesis.pins","version":1,"pins":{"<id>":<seed>}}`; closed keys; registered ids; seeds non-negative
integers. Studio: stored as this JSON text under settings key `generators/pins`.

## Candidates A/B (studio only)

Each holds the preview, a label ("A: <id> seed <n>") and symbolic metric values; the comparison is
`candidateDifferences(A, B)`.
