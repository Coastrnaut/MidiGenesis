# Data model: MG-3939

## Saved reply (Claude API)

`<settings folder>/claude-api/projects/<project key>/replies/<call id>.txt`: UTF-8 text, redacted, written atomically, once per call with text.

| Field of the result | Type | Meaning |
|---|---|---|
| `replyFile` | path, may be empty | the file with the reply; empty when there is none |
| `replyFileComplete` | yes/no | the file equals the reply byte for byte |

The same two fields are in `SendOutcome` (API route) and `VerbSendResult` (both routes). For Claude Code, `replyFileComplete` is yes whenever
there is a file.

## Kept reply (in the panel, never stored)

| Field | Meaning |
|---|---|
| text | the full reply |
| file, complete | from the result |

States: none → **kept** (not used) → none (deleted by the person, or replaced by the next reply). A kept reply is **at risk** while its file is
missing or not complete.
