# Data Model: MG-197 MCP resources and prompts

## Static resources

| uri | name | mimeType | content | required grant |
|---|---|---|---|---|
| midigenesis://guide/mgl/v1 | mgl-guide | text/markdown | `mgl::modelReference()` | catalog.read |
| midigenesis://schema/mgl/v1 | mgl-schema | application/schema+json | `mgl::mglSchemaText()` | catalog.read |
| midigenesis://catalog/engines/v1 | engine-catalog | application/json | `{catalog: "engines", version: 1, count, engines:[{id,name,version,category,roles[],params:[{name,min,max,default}]}]}` | catalog.read |
| midigenesis://guide/composer-workflow/v1 | composer-workflow | text/markdown | original workflow text | catalog.read |

Each list entry: `uri`, `name`, `title`, `description`, `mimeType`, `size` (bytes of the content).

## Template

`midigenesis://session/{session_id}/project/{project_id}/summary`, application/json, grant `score.read` (session restriction
applies). Content: `{project_id, name, revision, title, key, meter, tempo_bpm, bars, sections:[{name,bars}], tracks:[{name,role,notes,muted,locked}]}`.

## Prompts

| name | arguments (limit) | messages |
|---|---|---|
| compose_with_midigenesis | goal (required, 1..1000), style (optional, 1..80) | one user text message: fixed workflow instructions + `<user_data name="goal">` / `<user_data name="style">` blocks |
| review_candidate | session_id, project_id, candidate_id (required, opaque id patterns) | one user text message: compare, evaluate, report; never apply |
| learn_mgl | none | user text + embedded resource `midigenesis://guide/mgl/v1` |

## Errors

`-32602` (InvalidParams): unknown/invalid uri (`data.uri`), not granted (`data.reason` = `mcp.permission.denied`), unknown prompt,
missing/unknown/invalid argument (`data.argument`), non-empty cursor. `-32601`: resources/subscribe, resources/unsubscribe,
subscriptions/listen, completion/complete.
