# Data model: MG-4120

No stored format changes. The merge report gains entries:

| Part | In `taken` when | In `left_out` with |
|------|-----------------|--------------------|
| `title` | only the other version changed it, whole-song merge | `both_changed` (both changed it differently), `outside_scope` (part-merge) |
| `metre` | the current song has no note, only the other version changed it, whole-song merge | `metre_not_merged` (current song has notes), `both_changed`, `outside_scope` (empty song, part-merge) |

"Changed" compares with the common version. Title: the text as stored (default "Untitled"). Metre: the list of metre
changes (bar, numerator, denominator).
