# Data model: RP-188

## Register row (rp188-disposition-register.md)

| Field | Rule |
|---|---|
| id | b139 F1-F17, b133 J1-J7 / L1-L8, or R19-10/25/26/27 |
| severity | as given by the source review |
| status | applied / applied with a change / closed by a later pass / blocked (T6) / carried / not applied (spec FR-001) |
| where now | file:line on research/paper at the re-check commit, or "n/a" |
| commit | existing commit id that holds the edit (must resolve) |
| reason / source | b142/b137/b138 line, or the source line for blocked/carried rows |

## Re-check row (rp188-recheck.md)

| Field | Rule |
|---|---|
| place | register id and file:line |
| claim | short paraphrase |
| source | file:line or commit:path:line |
| verdict | supported / unsupported / contradicted (after any fix) |
| fix | old -> new text, or "none" |

## Slot row

| Field | Rule |
|---|---|
| file:line | location |
| text | the slot text as it stands |
| placeholder | yes / no |
