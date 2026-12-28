# Data model

No new record and no changed one. The three existing ones:

| Record | Names |
|---|---|
| `candidate.correction` (request) | original, instruction, base version, time |
| `candidate.stored` + candidate record (child) | task, base, maker, notes, time |
| `candidate.lineage` (link) | original, child, request |

| State | Before | Now |
|---|---|---|
| request, no child | a repeat stores a second request | the repeat uses it |
| child, no link | can come about; a repeat is refused | can't come about; an old one is linked on a repeat |
| child and link | a repeat returns it | the same |
