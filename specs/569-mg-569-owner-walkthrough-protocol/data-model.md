# Data model: MG-569

## Checklist item (table row)

| Field | Rule |
|---|---|
| ID | AU1..AU5 (Part A), US1..US6 (Part B), AC1..AC4 (Part C), HW1..HW3 (Part D); unique |
| Do | non-empty |
| Write down | non-empty |
| Reference | at least one link or path that exists |
| Status | `pending` / `not performed (reason)` / `performed (see records/<file>)` with an existing record |

## Owner feedback entry (table row)

| Field | Rule |
|---|---|
| Date | YYYY-MM-DD |
| Source | `records/<file>` (existing) or `owner message YYYY-MM-DD` |
| Owner's words | non-empty, quoted as given |
| Decision | optional |

Empty state: the sentence "No owner feedback has been given for Round 3 yet." and no table rows.
