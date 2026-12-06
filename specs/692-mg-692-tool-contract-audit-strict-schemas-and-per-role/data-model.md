# Data model: Tool contract audit (MG-692)

## Census (`mg.toolsafety.census`, version 1)

| Field | Type | Notes |
|---|---|---|
| format, version | string, int | `mg.toolsafety.census`, 1 |
| counts | object | `tools`, `registry_tools`, `song_tools`, `roles`, `findings` |
| tools | array of Tool row | sorted by name |
| roles | array of Role row | role-table order |
| findings | array of Finding | sorted by code, role, tool, path |
| pass | bool | true iff findings is empty |

## Tool row

| Field | Type | Notes |
|---|---|---|
| name | string | MCP-style name |
| source | `registry` or `song` | |
| hosts | array of string | sorted: `in_app`, `midigenesis_mcp`, `midigenesis_ws_mcp` |
| grant | string | `""` or `merge` |
| class | string | `read_only`, `candidate_write`, `project_mutation`, `export` |
| capabilities | array of string | sorted; empty for song tools |
| mutating | bool | class is `project_mutation` |
| closed, bounded, required_ok | bool | schema checks (FR-003) |
| unbounded_numbers | int | numeric properties without both bounds (information) |
| unbounded_strings | int | string properties without maxLength (information; a finding only when bounds is `schema`) |
| bounds | `schema` or `handler` | `handler` for song tools (provider strict subset forbids length bounds, MG-174) |
| strict | bool | offered to at least one role |
| roles | array of string | roles offering it, sorted |
| schema_sha256, description_sha256 | string | sha256 of canonical schema dump, of description |

## Role row

| Field | Type | Notes |
|---|---|---|
| role, kind | string | kind: planning, generation, analysis, offline |
| workspace_tools, session_tools | int | entries offered in each binding |
| strict_count | int | max of the two |
| classes | array of string | distinct declared classes, sorted |
| tools | array of string | entry names, table order |

## Finding

| Field | Type | Notes |
|---|---|---|
| code | string | `tool.open_schema`, `tool.unbounded`, `tool.required_missing`, `role.unknown_tool`, `role.class`, `role.mutating`, `role.too_many_strict`, `role.contract` |
| tool, role, path | string | empty when not applicable |
| message | string | one line |
