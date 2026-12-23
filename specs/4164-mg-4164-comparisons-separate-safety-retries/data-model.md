# Data Model: Answers after a safety stop as their own group

## Cells line (`factory cells --run`, MG-3526) — one new optional field

| Field | Type | Rule |
|---|---|---|
| `group` | text | `answered_after_safety_stop` or `safety_stop_unknown`; present only on such lines (FR-001..003) |

Group of a cell's last attempt (first rule that applies):
1. no attempt, or not an answer (bench state not done and not an accepted `safety_retried`) → no group;
2. record has a `safety_stop` object, or bench `safety_stop` is true → `answered_after_safety_stop`;
3. the run's arm route (run plan) is not `cli` → no group;
4. stream missing, empty, unreadable or over 64 MiB → `safety_stop_unknown`;
5. stream shows a safety stop, the safety event or a retry line, and no other model → `answered_after_safety_stop`;
6. otherwise no group.

## Cells summary (`factory cells --check`)

Today: `{lines, old, states:{done, stopped, refused, not_run}}`. Added only when a group count is above zero:

| Field | Content |
|---|---|
| `groups.answered_after_safety_stop` | count |
| `groups.safety_stop_unknown` | count |
| `groups.answered_after_safety_stop_cells` | cell numbers, file order; `--json` only |
| `groups.safety_stop_unknown_cells` | cell numbers, file order; `--json` only |
| `without_groups.lines` | lines in neither group |
| `without_groups.old` | old lines in neither group |
| `without_groups.states` | done, stopped, refused, not_run over those lines |

A `group` with another value → `factory.cell_incomplete` naming the line and `group`.

## MG-1221 cell record — one new optional field

| Field | Type | Rule |
|---|---|---|
| `safety_stop_group` | text | `answered_after_safety_stop` or `safety_stop_unknown`; another value → `backend_fields.safety_stop_group` |

## Analysis plan unit (MG-1222) — one new optional field

| Field | Type | Rule |
|---|---|---|
| `safety_stop_group` | text | only `included`; another value → `backend_check.plan` |

## Backend check report — added only when a cell record has the mark

- `safety_stop_groups`: per unit name, `{answered_after_safety_stop, safety_stop_unknown, included}`.
- `counts.answered_after_safety_stop`, `counts.safety_stop_unknown`: totals over all cell records.
- Defect `backend_check.safety_pooled` (unit, message with both numbers) for an undeclared mixed unit.
