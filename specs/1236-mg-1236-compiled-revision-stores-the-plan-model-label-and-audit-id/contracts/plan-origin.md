# Contract: plan origin

- `compilePlan(bridge, {source, seed, baseToken, label, planAuditId})`: with `planAuditId` the audit row must exist
  (`ws.plan.audit` "no audit row N"), be completed (`ws.plan.audit` "... is <outcome>") and name a model
  (`ws.plan.audit` "... names no model"); checked before anything is written. Each version the compile writes with
  kind `mgl_compile` carries the origin; a following `lock_change` version (plan-declared locks) carries none.
- Service: `planOrigin` with a kind other than `mgl_compile` -> `ws.service.plan_origin`; invalid label or id ->
  `ws.service.plan_origin`. Stored as `"plan_origin": {"model": "<label>", "audit_id": N}` only when set.
- Read: a malformed stored origin -> `ws.service.metadata` ("invalid plan origin").
- JSON (studio revision show, history list): `"plan_model": "<label>", "plan_audit_id": N` present only when set.
- CLI: `studio plan apply --mgl F --base-revision R --plan-audit-id N`.
