# Data model: MG-1042

## Definition `mg.kit.definition/1`

| Field | Type | Rule |
|---|---|---|
| `schema` | string | exactly `mg.kit.definition/1` |
| `id` | simple id | unique across the run's files |
| `question` | string | 1-500 characters, UTF-8 |
| `brief_set` | object `{id, version}` | id simple id; version integer 1..2^31-1; listed in the brief-set catalog |
| `seeds` | list of integers | 1..1024 items, each 0..4294967295, unique |
| `design` | object `{unit, pairing}` | unit `brief` or `brief_seed`; pairing `brief_seed`, `brief` or `none` |
| `arms` | list of arm | 2..16 items, ids unique |
| `checks` | list of simple ids | 0..64, unique |
| `analysis` | object `{primary, method}` | both simple ids; `primary` is one of `checks` |
| `outputs` | object `{midi, blind_packet}` | booleans |
| `requested_mode` | string | `offline_development`, `mock`, `replay`, `dry_run`, `local_model`, `paid` |
| `requested_budget_usd` | string | `0` or decimal with at most 6 decimals; `0` required in the first four modes |
| `draft` | true | only in `kit migrate` output; refused by validate |
| `migration` | object | only with `draft` |

Arm: `{id, operation, version, params}`; `operation` simple id, `version` integer >= 1, `(operation, version)` in the
operation catalog; `params` object of at most 32 simple-id keys to string, integer, boolean or list of those.

## Operation catalog `mg.kit.operations/1`

`{"schema": "mg.kit.operations/1", "operations": [{"id": "...", "version": 1}, ...]}`; pairs unique.

## Brief-set catalog `mg.kit.brief_sets/1`

`{"schema": "mg.kit.brief_sets/1", "brief_sets": [{"id": "...", "version": 1, "sha256": "<64 hex>"}]}`.

## Migration block (draft only)

`{"legacy_entry": "E01", "legacy_entry_sha256": "...", "registry_sha256": "...", "fields": [{"field": "cost",
"legacy": <value>, "disposition": "mapped|not_representable|research_decision", "note": "..."}]}`; one row per
legacy field in the fixed order of FR-009.

Legacy dispositions (fixed table): `cost` → mapped to `requested_mode` (offline → offline_development, paid →
research_decision); `id` → mapped into `id` (lower case, `legacy-` prefix); `depends_on`, `depends_reason` →
research_decision; `entry_sha256`, `feature`, `r6` → mapped into the migration block only; `inputs`, `outputs` →
not_representable (paths; ids needed); `runner`, `studio_steps` → research_decision (operation choice).

## Differences file `mg.kit.differences/1`

`{"schema": "mg.kit.differences/1", "rows": [{"field": "...", "legacy": "...", "successor": "...", "note": "..."}]}`;
at least one row.

## Successor record `mg.kit.successor/1`

`{schema, legacy: {entry, entry_sha256, registry_sha256}, successor: {id, definition_sha256}, dispositions: [...],
differences: [...], equivalence: "not_claimed" | "equivalent", signoff: "" | "<ref>", tool_version}`.

## State

Draft definition → (person resolves the migration block, removes `draft`) → definition (validates). A successor
record is write-once; a new mapping is a new file.
