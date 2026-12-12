# Contract: MCP recipe tools (read-only, capability `catalog.read`, tool_version 1)

| Tool | Input (closed) | Output |
|------|----------------|--------|
| `recipe.list` | `{}` | `{recipes:[{id,version,name,use_case,roles:[string]}], count}` in catalog order |
| `recipe.describe` | `{id: string 3..48 ^[a-z][a-z0-9_]{2,47}$}` | `{recipe: mg.recipe/1 object, migration?: {from,to,reason}}` (migration present only for a migration source); unknown id: error `recipe.unknown` at `/id` |
| `recipe.validate` | `{recipe: object}` (the document, closed and bounded: strings <= 1024, roles <= 12, params <= 32; role `params` is a list of `{name, value}` because input objects must be closed, converted back to the object form before validation) | `{valid: bool, findings:[{code,field,message}]}` equal to the CLI `validate --json` of the same document |

None composes, stores a candidate, changes a session or project, writes, or connects. Existing tools unchanged.
