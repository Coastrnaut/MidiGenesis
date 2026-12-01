# Data model: MG-449

**PromptTemplate** (`mg.composer.template/1`):

| Field | Rule |
|---|---|
| schema | `mg.composer.template/1` |
| id | `[a-z0-9_]{1,48}`, unique in the catalogue |
| name | 1..64 bytes |
| category | `genre` or `arrangement` |
| description | 1..300 bytes |
| body | 1..2000 bytes; `{param}` placeholders only for declared parameters; no other braces |
| parameters | <= 8; each id `[a-z][a-z0-9_]{0,23}` unique, label 1..48 bytes, kind `choice` (choices 1..12, each 1..48 bytes, default in choices) / `number` (min < max, step > 0, default in range) / `text` (max_length 1..80, default within) |
| brief | optional fields of the MG-447 brief: genre (preset id), mood, tempo, meter, duration_seconds, instruments, constraints; a number field may be a whole-value placeholder string `"{param}"` bound to a number parameter; string entries may contain placeholders |

Every parameter must be used at least once (body or brief). All strings pass the safety scan.

**TemplateValues**: map parameter id -> text value (numbers as decimal text).

**RenderedTemplate**: `brief` (SongBrief), `preview` (== brief.prompt), `templateId`.
