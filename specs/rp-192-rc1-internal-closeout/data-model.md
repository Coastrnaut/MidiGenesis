# Data model: RP-192

## Inventory row

| Field | Rule |
|---|---|
| unit | entry id, side line, paid line, block or lane |
| kind | entry / side line / paid line / block / lane |
| status | ruled status with source, or "unknown (T6)"; values after T6 from REV-11 fill sheets §1.1 (ran, not run (reason code), not estimable (reason), excluded by timeout guard) |
| build | commit id from registration or the manuscript |
| intended | registered or planned units with source, or "unknown (T6)" |
| attempted | "unknown (T6)" until filled from verified files |
| evaluable | "unknown (T6)" until filled from verified files |
| A-D | "unknown (T6)" except where fixed by ruling (D final) |
| source | file:line or section |

## Receipt row: number, state, close condition, source.
## Placeholder row: file:line, marker, fill source, state (open until T6).
## Disclosure check row: entry or Table 11 item, sentence source, present at (file:line) — blank until the fill.
