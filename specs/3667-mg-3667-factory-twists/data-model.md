# Data Model: MG-3667

## Sheet additions (mg.factory.sheet/1)

| Field | Type | Rule |
|-------|------|------|
| variants | list of {id, text} | optional; ids 1-32 of a-z 0-9 -, unique, not "none"; text 1-4000 bytes, no CR, no `<<` |
| assign | object | required when variants exist, absent otherwise |
| assign.rule | "mod" or "seeded" | |
| assign.divisor | int 1-64 | mod only |
| assign.map | list of D strings | mod only; each a variant id or "none" |
| assign.none_weight | int 0-64 | seeded only; default 0 |

Both fields are part of the canonical sheet JSON and of `sheet.sha256`.

## Manifest addition (mg.factory.prompt/1)

| Field | Type | Rule |
|-------|------|------|
| variant.id | string | a variant id or "none" |
| variant.sha256 | string | sha256 of the text filled into `<<TWIST>>` (empty text for none) |
| variant.rule | string | "mod D" or "seeded" |

Absent for sheets without variants.
