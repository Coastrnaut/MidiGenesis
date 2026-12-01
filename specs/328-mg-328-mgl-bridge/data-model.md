# Data model: MG-328 MGL bridge

No schema change (MG-319 `revisions.plan_state` and the checkpoint draft blob already exist).

| Entity | Fields | Rules |
|---|---|---|
| PlanView | state (none, attached, detached), planText (canonical MGL), detachReason | derived from the envelope only |
| Plan mirror | score metadata `mgl.plan` | present iff state attached; equals canonical text of the attached plan |
| DraftBundle | schema `mg.studio.drafts/1`, drafts {key -> text} | key `[a-z0-9._-]{1,64}`; text <= 1 MiB; bundle <= 4 MiB; keys used: `mgl.source`, `composer.session` (MG-330) |
| CompileRequest | source (<= 1 MiB), seed, baseToken, label | committed as kind mgl_compile by the person |

Transitions: none/detached -> attached (compilePlan); attached -> detached (manual edit changing music; reason
"manual edit: <label>", mirror removed); attached -> attached (lock-only gesture, compile); detached -> detached
(further manual edits keep the first reason).
