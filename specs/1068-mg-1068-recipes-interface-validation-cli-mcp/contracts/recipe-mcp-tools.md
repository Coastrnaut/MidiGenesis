# Contract: MCP recipe tools (read-only, capability `catalog.read`, tool_version 1)

| Tool | Input (closed) | Output |
|------|----------------|--------|
| `recipe.list` | `{}` | `{recipes:[{id,version,name,use_case,roles:[string]}], count}` in catalog order |
| `recipe.describe` | `{id: string 3..48 ^[a-z][a-z0-9_]{2,47}$}` | `{recipe: mg.recipe/1 object, migration: null or {from,to,reason}}`; unknown id: error `recipe.unknown` at `/id` |
| `recipe.validate` | `{recipe: object}` (the document, bounded: strings <= 512, roles <= 12, params <= 32) | `{valid: bool, findings:[{code,field,message}]}` equal to the CLI `validate --json` of the same document |

None composes, stores a candidate, changes a session or project, writes, or connects. Existing tools unchanged.
