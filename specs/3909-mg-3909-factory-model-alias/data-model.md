# Data Model: MG-3909

## Arm (mg.factory.arm/1, unchanged schema)

| Field | Rule |
|-------|------|
| `model` | `cli` route: exactly `opus`, `sonnet` or `haiku` makes an alias arm; any other value is handled as today (a full `claude-` id; other text refused at send with `cli.model_invalid`). Other routes: any non-empty label (unchanged). |

Pinned arm (in run.json and the label input): for an alias arm, `model_alias` = the alias is added. A fixed-id arm's
pinned arm is unchanged.

## model-resolved.json (mg.factory.model_resolved/1) — alias arms only

| Field | Type | Meaning |
|-------|------|---------|
| `schema` | string | `mg.factory.model_resolved/1` |
| `alias` | string | the arm's alias |
| `model` | string | the current accepted resolved model ("" until the first answer) |
| `since` | object | {cell, attempt} of the first answer by `model` |
| `boundaries` | array | [{from, to, cell, attempt, at, at_utc, accepted_at (null while pending), accepted_at_utc}] |

Transitions: empty → model set by the first non-empty answer. model A, answer B → boundary {A→B} pending, run pauses.
Pending → accepted by `factory consent` (model becomes the newest pending `to`).

## Attempt record additions (alias arms only)

| Field | Meaning |
|-------|---------|
| `model_alias` | the arm's alias |
| `model_resolved` | the answering model from the init line ("" when absent) |
| `model_boundary` | {from, to} when this cell was answered by a model other than the run's accepted model |

## consent.json addition

`model_boundaries_accepted`: the boundaries accepted by this consent; present only when at least one was pending.

## Model catalogue report (mg.factory.models/1, `--json`)

| Field | Meaning |
|-------|---------|
| `package` | the file scanned ("" when none) |
| `readable` | bool |
| `version` | text or "unknown" |
| `version_source` | versions_folder, versions_same_size, package_json, unknown |
| `ids` | sorted unique ids found |
| `likely` | {opus, sonnet, haiku}: highest non-dated id per family or "" |
| `bytes_read` | number |
| `files_read` | the files opened |
| `note` | "the CLI resolves the alias at send time; each cell records the model that answered" |
