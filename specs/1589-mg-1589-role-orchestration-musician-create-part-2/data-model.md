# Data model: MG-1589

- **AiSongRoleChoice**: `role` (profile id), `title`, `defaultOn` (in `aiSongSessionRoles()`), `alwaysOn`
  (`reviewer`, `coordinator`). 20 entries in role-profile order.
- **Chosen roles**: a set of role ids; `aiSongRolesFor(chosen)` returns the runnable ones in coordinator run order, plus
  `coordinator` when listed. An empty working set is refused (`orch.roles.empty`).
- **Run log entry** (existing): role, stage, kind, message. New kinds used: `finding` / `note` by the five roles,
  `note` by `coordinator` ("coordinating: <roles>; budgets steps N, calls N, proposals N").
