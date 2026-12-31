# Data Model: MG-5376

Nothing is stored. The answer has one more field, made when it is asked for.

| Part | Rule |
|---|---|
| action | undo, redo or reject; undo and redo are the stored operation of the version |
| before, after | version ids: first parent and shown version; for reject the proposal's base and its candidate |
| applied | false only for reject |
| added, removed, changed | note ids, ascending, no id in two lists; all three always there, also empty |
| error | code and message; then before, after, applied and the lists are left out |

The JSON is in [contracts/note-difference.md](contracts/note-difference.md). Which notes count as changed: MG-3494.
