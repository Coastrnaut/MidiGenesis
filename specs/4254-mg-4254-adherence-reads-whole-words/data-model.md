# Data Model: MG-4254

## Adherence brief (`midigenesis.brief/1`)

| Field | Type | Rule |
|-------|------|------|
| `reading` (new, optional) | whole number | 2..newest (3); absent = 1; other values refused, `adherence.brief.value` |
| `prompt` | text | read with the brief's reading |

The in-memory brief keeps the reading used (1, 2 or 3) and whether the mark was present.

## Report (`midigenesis.adherence/1`)

| Place | Field | When |
|-------|-------|------|
| `prompt` object | `reading` (number) | always when there is a prompt object |
| `prompt` object | `reading_note` (text) | unmarked brief whose readings differ |
| studio adherence report | `brief_reading` (number) | the brief has a prompt |

Everything else in the report is unchanged for an unmarked brief (FR-006).
