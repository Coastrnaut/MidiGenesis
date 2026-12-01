# Data model: MG-336 Architecture integration

| Entity | Fields | Rules |
|---|---|---|
| Edit path (inventory row) | kind (service change kind or "candidate"/"checkpoint"/"workspace"), path name, entry file, entry symbol, service operation, actor | file exists; symbol text present in the file; service operation is one of commit, restore, createBranch, checkpoint, create |
| Architecture rule | id, layer/targets/paths, forbid/patterns, allow, adr | cites an Accepted ADR that lists it |

Inventory format (Markdown table, one row per path):
`| Kind | Edit path | Entry file | Entry symbol | Service operation | Actor |`.
