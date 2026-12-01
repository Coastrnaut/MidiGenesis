# Data model: MG-447

**SongBrief** (`mg.composer.brief/1`, canonical JSON, sorted keys):

| Field | Type | Rule (validate) | Parse rule |
|---|---|---|---|
| schema | string | must equal `mg.composer.brief/1` | required |
| prompt | string | <= 16384 bytes, UTF-8, no control chars except tab/CR/LF, no key-shaped token | required (may be empty) |
| genre | string? | a `gen::genrePresets()` id (case-insensitive) | <= 64 bytes |
| mood | string? | 1..128 bytes, no control chars | <= 128 bytes |
| tempo | number? | 20..300 | number |
| meter | {numerator, denominator}? | 1..32 / 1,2,4,8,16,32 | integers |
| duration_seconds | number? | 2..1200 | number |
| instruments | string[] | <= 16 items, each 1..64 bytes | <= 16 items |
| constraints | string[] | <= 32 items, each 1..300 bytes | <= 32 items |

Unknown keys, wrong types, over-long lists and texts are parse errors (drafts may still hold out-of-range numbers,
which `validateBrief` reports per field). Empty brief = empty prompt and no structured field.

**BriefTicket**: text (canonical), hash (SHA-256 hex of text), branch, checkpoint (CheckpointId).

**Draft key**: `composer.brief` in the branch's checkpoint draft bundle (`mg.studio.drafts/1`).
