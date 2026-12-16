# Data model: MG-3578

| Field | Type | Rule |
|---|---|---|
| id | text | sha256 of recordText; set by the store |
| parentIds | list of text | empty for a root; one parent for an edit |
| tool | text | non-empty |
| toolVersion | whole number | >= 1 |
| parameters | name → text, sorted | no credentials or prompts (FR-007) |
| seed | whole number | as given |
| baseToken | text | the workspace revision the proposal was made on |
| baseHash, resultHash | text | event hashes of base and result |
| scope | tracks, begin, end | from the proposal |
| added, removed | note ids, ascending | in scope tracks, result vs base |
| approval | approved, approver, label | not hashed |

States: kept → approved (once) → (undo returns the base; the record stays approved and cannot be approved again).
kept → discarded (gone). approved → discard refused.
