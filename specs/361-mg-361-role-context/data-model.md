# Data model: MG-361 Role context

## Per-role tool sets

**ToolClass** is one of `read`, `analyze` or `propose`.

**RoleToolEntry** has these fields:

- `tool`: the MCP tool name.
- `cls`: the tool's `ToolClass`.
- `optional`: the optional input parameters that are offered.

**RoleToolSet** has these fields:

- `role`: one of the 20 role profiles.
- `tools`: at most 12 entries.

The sets follow these rules:

- An offline-only role has an empty set.
- A `propose` entry may only appear in the set of a role whose `proposesChanges` is true.
- The set table is versioned. The current version is `kRoleToolSetVersion` = 1.

## TaskContext

| Field | Content |
|---|---|
| `context` | JSON with schema `mg.role.context/1` (see below) |
| `text` | Compact canonical JSON of `context` |
| `bytes` | Byte length of `text` |
| `estimatedTokens` | `bytes / 4` |
| `hash` | SHA-256 of `text` |
| `baseRevision`, `baseToken` | The base revision of the task |
| `tools` | Names of the offered tools |
| `toolSetVersion` | Version of the tool-set table used |

The `context` JSON has these top-level keys:

- `schema`: `mg.role.context/1`
- `task`: `{key, kind, role, queue}`
- `base`: `{revision, token, content}`
- `scope`: `{region, tracks}`
- `notes`: `{revision, notes:[{id, track, bar, start, duration, pitch, velocity, locked}], truncated}`
- `summary`: MG-220 context
- `score_motifs`: `[{id, degrees, durations}]`, bounded to 16
- `task_constraints`: `[...]`
- `tools`: `[...]`
- `toolSetVersion`

## Record event

Event kind `task.context` (subject: the task) has this payload:

```json
{"hash", "bytes", "estimatedTokens", "baseRevision", "toolSetVersion", "tools": [...]}
```

The payload never includes the context text.

## Bridge records (mg_mcp)

**StagedProposal** has these fields:

- `tool`
- `candidateRevision`
- `candidateBranch`
- `candidateHash`
- `baseToken`

**RoleToolRun** has these fields:

- `proposals`: the staged proposals.
- `calls`: the tool names, in call order.
- `mainToken`: the main token at build time.
- `mainChanged`

**RoleToolIssue** has these fields:

- `role`
- `tool`
- `code`: one of `unknown`, `class`, `inadmissible`, `name`, `limits`, `schema`
- `message`
