# Data model: MG-5308

Nothing is stored. In memory, for each open song:

| Name | Meaning | Changes |
|---|---|---|
| Main as last seen | id of a version of main, or none when main couldn't be read at the opening | while main is shown: always the version shown; at a switch to another branch: the version left; after a promotion: its new version; after a yes: the version asked about (for this press) |

## States at a press

| Stored main | Result |
|---|---|
| is the seen version | as before |
| another version, same content | as before |
| another version, other content | question with the changed places |
| another version, the seen one can't be read or isn't known | question that says the change can't be named |
