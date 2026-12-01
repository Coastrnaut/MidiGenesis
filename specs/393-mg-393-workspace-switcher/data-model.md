# Data model: MG-393

| Entity | Fields | Rules |
|---|---|---|
| Shell choice | `classic` (default) or `studio2` | window option from `--shell`; unknown -> classic + message; not persisted |
| Workspace selection | compose, edit, arrange, analyze, history | per-user setting `shell/workspace`; unknown -> compose + invalid flag; empty = first run |
| Workspace command | `actionWorkspace<Label>`, key Ctrl+<digit 1..5> | view state only; never needs or changes the song |
