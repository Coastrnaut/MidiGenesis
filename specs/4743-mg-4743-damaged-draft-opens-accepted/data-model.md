# Data model: A song with a damaged newest draft still opens at its accepted version

Nothing new is stored.

| In memory | Field | Meaning |
|---|---|---|
| Unreadable draft | `record` | the first record of its branch that holds it |
| | `branch`, `archived` | the branch's name; whether it is archived |
| | `damaged` | true: the bytes are not those that were saved; false: whole bytes, but no draft |
| | `older` | when the older draft that stands in for it was first saved; empty when there is none, or when a newer whole draft exists |
| Restored texts (MG-5220) | `unreadable` | drafts newer than the offered one that can't be read |
| | `older` | the first record of the offered draft, when it has typed text |
| Stored drafts (MG-4387) | `unreadable` | now also when the answer is a record without typed text |
| Song damage (MG-4049) | `drafts` | every damaged draft of the song, newest first |
| Damage context (MG-4114) | `draft`, `draftBranch` | the first record of the draft that the damaged part is, and its branch; empty when a version uses it |
