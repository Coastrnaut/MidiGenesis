# Data Model: MG-196 MCP permissions

## Capability classes

| Class | Required capability | Default granted |
|---|---|---|
| read_only | mgl.read / score.read / catalog.read / audit.read (no write capability) | yes |
| candidate_write | candidate.write, or workspace.session for session lifecycle tools | workspace.session yes; candidate.write no |
| export | export.render | no |
| project_mutation | project.mutate | no (embedding API only) |

## PermissionPolicy

`granted`: sorted set within the closed capability set. Starts with the defaults. `grantFromLaunch(cap)`: only `candidate.write`,
`export.render` (else `mcp.permission.not_grantable` for closed-set names, `mcp.permission.unknown_capability` otherwise).
`grant(cap)`: any closed-set capability (embedding application). `revoke(cap)`. `missing(tool)`: tool capabilities not granted.

## Session restriction

`Session::restriction`: optional set; effective grants for a call naming that session = policy grants intersected with the set
(`workspace.session` and `audit.read` always kept). Set by `WorkspaceSessions::restrictSession` (errors: unknown session, unknown capability).

## AuditEntry / AuditLog

`seq` (1..), `tool` (<= 64 bytes), `side_effect`, `capabilities`, `decision` allowed|denied|unknown_tool, `outcome` ok|error|not_run,
`duration_ms`. Capacity 256 (oldest dropped), `total`.

## permissions.status output

`granted[]`, `not_granted[]`, `launch_grantable[]`, `session_restriction[]` (only with a restricted `session_id`),
`audit[]` (newest last, `audit_limit` 0..100, default 20), `audit_total`, `audit_capacity`.
