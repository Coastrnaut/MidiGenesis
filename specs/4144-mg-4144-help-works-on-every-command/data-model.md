# Data model: Asking for help never does anything else

**Command** (one row of the table in `midigenesis`)

| Field | Meaning |
|---|---|
| name | the first word of the line |
| run | for a command with a parser of its own |
| options | for a command whose options are in `commandOptions()` |
| usage | writes the usage to a stream; empty when the lines of the general help are the usage |

Exactly one of `run` and `options` is set. Nothing is stored on disk.
