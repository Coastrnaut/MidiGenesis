# Contract: what each route answers at a limit

| Route | Above the limit | Exit code | Code |
|---|---|---|---|
| any save into a song folder | nothing is stored; in the studio the edit stays in the window | 5 on `studio` | `ws.blob.too_large` |
| `studio snapshot`, `studio export`, `studio lab plant` as `.mgproj` | nothing is written | 6 | `studio.export.too_large` |
| `midigenesis_ws export --format mgproj` | nothing is written | 6 | `project.too_large` |
| `midigenesis` commands that write a project | nothing is written | as for a failed write | `project.too_large` |
| studio: Save, recovery copy | nothing is written; the message is shown | - | `project.too_large` |
| studio: autosave of a song without a folder | the journal is unchanged; a window says it once, the label stays | - | `journal.too_large` |

An earlier file under the same name keeps its bytes after each refusal.
