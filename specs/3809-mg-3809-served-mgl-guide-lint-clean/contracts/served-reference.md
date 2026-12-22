# Contract: the served MGL reference

| Surface | Before | After |
|---|---|---|
| `midigenesis mgl examples [--out FILE]` | older reference | corrected reference; options and exit codes unchanged |
| MCP `resources/read` of `midigenesis://guide/mgl/v1` | older reference | corrected reference; same address, name, title and media type |
| MCP `resources/list`, description of the guide | SHA-256 of the older text | SHA-256 of the corrected text |
| MCP prompt `learn_mgl` | embeds the older reference | embeds the corrected reference |
| Plan prompt versions 1 to 7 | | unchanged, byte for byte |

"Clean" means: 0 errors and 0 warnings from the plan check and from the lint with the options of `midigenesis mgl validate --lint`, and
no skipped rule.
