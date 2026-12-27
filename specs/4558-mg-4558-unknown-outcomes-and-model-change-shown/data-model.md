# Data model: MG-4558

- **Uncertain count**: integer >= 0, from the open song folder's provider usage; 0 when no folder is open.
- **Session record**: new optional `modelChanges` (list of strings, each a `RoleModelChange::text`), written before the first send; absent when empty.
