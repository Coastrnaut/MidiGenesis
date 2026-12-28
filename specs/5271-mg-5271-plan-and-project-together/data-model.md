# Data model

The note: `.<project file name>.unfinished-save`, in the project's folder. First line JSON, then the new project file as it is.

| Field | Meaning |
|---|---|
| `unfinished_save` | 1, the version |
| `plan` | the plan's place, seen from the project's folder; in full if there is no such way (another drive) |
| `plan_before`, `project_before` | SHA-256 of what lay there; empty: no file |
| `plan_new` | SHA-256 of the new plan |
| `project_bytes`, `project_new` | length and SHA-256 of what follows |

| Plan is | Project is | Meaning | What is done |
|---|---|---|---|
| new | before | stopped between the two | the project is written, the note goes; said |
| any | new | all done | the note goes |
| before | before | nothing had begun | the note goes |
| other | before | the plan was changed since | files left, the note goes; said |
| any | other | the project was changed since | files left, the note goes; said |
| or the project can't be read | | not known | nothing; the note stays |

If the plan's old and new content are equal, "new" counts. A note whose length or fingerprints don't fit isn't followed.
