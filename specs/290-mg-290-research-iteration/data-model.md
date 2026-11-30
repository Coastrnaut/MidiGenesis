# Data model: MG-290 research backlog

File `docs/research/round2-backlog.json`, schema `midigenesis.research_backlog`, `schema_version` 1.

## Top level

| Field | Type | Rule |
|---|---|---|
| `schema` | string | `midigenesis.research_backlog` |
| `schema_version` | int | 1 |
| `statement` | string | non-empty scope/honesty statement |
| `items` | array of BacklogItem | >= 1, unique `id` |
| `iterations` | array of IterationRecord | unique `id` |

## BacklogItem

| Field | Type | Rule |
|---|---|---|
| `id` | string | `RB-NNN`, unique |
| `title` | string | non-empty |
| `origin` | string | `MG-NNN` |
| `priority` | string | `P1`, `P2`, `P3` |
| `finding` | string | non-empty: what was observed |
| `hypothesis` | string | non-empty, falsifiable |
| `evidence` | array of EvidenceRef | >= 1 |
| `counterevidence` | string | non-empty: competing explanation or contrary data |
| `planned_change` | string | non-empty |
| `module` | string | owning code path or document |
| `scope` | string | `in-scope`, `needs-off-limits-module`, `owner-blocked` |
| `status` | string | `open`, `fixed`, `reported`, `owner-blocked`, `rejected` |
| `next_experiment` | string | non-empty |
| `sources` | array of string | each an id in `docs/research/sources.json` (may be empty) |
| `iteration` | string | required when `status` = `fixed`: id of an IterationRecord |

Status rules: `fixed` needs `iteration`; `reported` needs `scope` = `needs-off-limits-module`; `owner-blocked`
needs `scope` = `owner-blocked`.

## EvidenceRef

| Field | Type | Rule |
|---|---|---|
| `path` | string | repository-relative file that exists |
| `locator` | string | non-empty (JSON pointer, section, table row or test name) |

When `path` ends in `.json` and `locator` starts with `/`, the pointer must resolve in that file.

## IterationRecord

| Field | Type | Rule |
|---|---|---|
| `id` | string | `IT-N` |
| `before_revision` | string | git revision of the pre-fix reports |
| `data` | string | `tuning set only; no holdout; no human data` (exact) |
| `changes` | array of string | non-empty |
| `benchmark` | object | `before` and `after` ComparisonSummary lists, `failed_cells` {before, after} per arm |
| `validity` | object | `before` and `after` {failure count, rank-stability rows} |

ComparisonSummary: `comparison`, `outcome`, `run`, `pairs`, `excluded`, `mean_difference`, `r`, `p`, `holm`.
