# Data model: MG-3809

| Entity | Fields | Rule |
|---|---|---|
| Served reference | rules text, 8 examples (id, purpose, plan text), SHA-256 | equal in the command, the MCP resource and the MCP prompt; every example has 0 findings |
| Older reference | rules text, the same 8 ids, SHA-256, 10 known warnings | only inside plan prompt versions 1 to 3, 5 and 6; never changed here |

No state changes and nothing is stored.
