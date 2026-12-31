# Contract: the limit of the drafts

Reason code: `ws.draft.limit`, as before.

| Case | Sentence of the reason |
|---|---|
| One draft is longer than 1 MiB | "a draft is limited to 1 MiB" (as before) |
| The stored form would pass 4 MiB and get longer | "the texts of this branch would need more than 4 MiB when stored (a quote or a line break counts twice); shorten one of them" |
| A stored text is longer than any version could write | "the draft bundle exceeds 25 MiB" |

Where a person reads the second sentence:

| Place | Text |
|---|---|
| Plan editor, while typing (this feature since 2026-12-31, the words of MG-4942) | "Not stored with the song: <reason>. This text is only in this window." |
| Brief panel, while typing | "The brief cannot be kept: <reason>" |
| Status of an AI run whose record is refused | "... (session not saved: <reason>)" |
| Switch of a read-only song (comes with MG-4767, not on main yet) | "a text typed here can't go along (<reason>)" |

The other callers show the reason as they show every refusal.
