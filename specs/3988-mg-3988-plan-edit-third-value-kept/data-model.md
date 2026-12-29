# Data model: MG-3988

## Decision of a differing field (`decisions[]` in the adoption event)

| Member | `brief_kept` | `plan_accepted` | `editor_value` (new) |
|---|---|---|---|
| `field` | tempo, meter, key | same | same |
| `brief`, `plan` | both values as text | same | same |
| `source` | `default` or `invalid_plan_value` | `accept_plan_value` | `plan_editor` |
| `value` | not written | not written | the used value as text |

Reading: a missing `value` is empty. Entries of the first two kinds have the same bytes as before.

## Outcome

| Reviewed value | Box off | Box on |
|---|---|---|
| the brief's, or an empty key | brief's | plan's (if it can be used, else brief's) |
| the plan's | brief's | plan's |
| neither | reviewed value | reviewed value |
