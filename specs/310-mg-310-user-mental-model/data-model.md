# Data model: MG-310

## Term (glossary.md, `### <Term>` section)

| Field | Rule |
|---|---|
| heading | one of the 17 required terms (case-insensitive match) |
| Label | non-empty; the exact UI label; sentence case |
| Definition | 1..40 words; no avoided word of any term |
| Not | non-empty; what it is not / common confusion |
| Avoid | comma-separated words (may be "none"); whole-word, case-insensitive |
| Related | comma-separated glossary terms; each must exist |

## Label mapping (table under "## Today's labels")

Columns: Today's label | Studio 2.0 label | Why. Studio 2.0 label must contain a glossary label or be marked "(unchanged)".

## Sample workflow (`#### Workflow N: <title>` under "## Sample workflows")

Persona line, numbered steps. Bold terms (`**x**`) must be glossary labels or terms; at least 3 distinct terms; no avoided word.
