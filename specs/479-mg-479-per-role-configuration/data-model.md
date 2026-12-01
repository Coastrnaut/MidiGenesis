# Data model: MG-479 Per-role configuration

| Entity | Fields | Rules |
|---|---|---|
| RoleConfiguration | role, providerProfile ("offline" or "pp_" + 16 hex), model (the profile's model, "" offline), budget {maxRequests 0..20, maxOutputTokens 0 or 256..32768}, settings {toolsEnabled} | offline: maxRequests 0 and tools off |
| StoredRoleConfiguration | config, version (1, 2, ...), actor ("user"), reason (<= 2000 bytes), consent {required, confirmed}, at | newest event per role is current |
| role.config event | subject = the workspace id (events.subject holds 40-character ids), role in the payload; payload {"schema":"mg.role.config/1","version","config":{...},"actor","reason","consent":{"required","confirmed"}} | no credential, key, e-mail or path |
| RoleConfigPreview | problems [{code, message}], consentRequired, consentStatement, statements, unchanged | |
| RoleApplyPlan | entries {task, key, state, fromProfile, toProfile, change, reason} | from the MG-461 handoff preview: change = the handoff switches the task |
| role.config.applied event | subject = session id; payload {"schema":"mg.role.config.applied/1","role","version","tasks":[...],"callBudget"} | |

Problem codes: orch.roleconfig.role, orch.roleconfig.offline_only, orch.roleconfig.profile_missing,
orch.roleconfig.model, orch.roleconfig.budget, orch.roleconfig.tools, orch.roleconfig.reason.
Service errors: orch.roleconfig.actor, orch.roleconfig.stale, orch.roleconfig.invalid (preview problems),
orch.roleconfig.consent, orch.roleconfig.none (apply without a stored configuration), ws.store.read_only, ws.store.*,
and MG-360 reassignment errors.
