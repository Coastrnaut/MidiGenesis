# Data model: MG-2980

## RoleOutputRequest
| Field | Type | Rule |
|---|---|---|
| role | text | non-empty, unique in the plan (else `orch.output_budget.role`) |
| planned | integer | >= 1 (else `orch.output_budget.planned`) |
| minimum | integer, optional | absent = planned; 1..planned (else `orch.output_budget.minimum`) |
| enabled | bool | default true |

Session output limit: integer >= 1 (else `orch.output_budget.limit`).

## RoleGrant
role, planned, minimum, granted, status (`granted` | `reduced` | `skipped`), reason (`""` | `reduced_to_rest` |
`budget_exhausted` | `disabled`).

## Plan JSON (`mg.role_output_budget/1`)
{schema, limit, total_granted, rest, roles:[{role, planned, minimum, granted, status, reason?}]}; reason is present for
reduced and skipped roles only.

## Guard state
per role: granted, reserved (sum of reservations); remaining = granted - reserved. Never decreases `reserved`.
