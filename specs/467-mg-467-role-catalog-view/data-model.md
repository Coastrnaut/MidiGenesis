# Data model: MG-467 Role catalog view

All entities are derived read models (never stored).

- **VizCue** (agent_viz.h): `word`, `symbol` (UTF-8 glyph), `colorToken` (MG-312 theme colour name), `icon` (MG-312 icon id or "").
- **RoleCapability**: `proposesChanges`, `mayUseProvider`, `taskKinds` (names), `coordinatorStage` (optional name),
  `toolCount`, `runnable`.
- **RoleCatalogStatus**: `Available | Assigned | Skipped | Completed | ContractOnly | Unknown`.
- **RoleWorkItem**: `role`, `state` (MG-357 state name or MG-330 status word), `id` (task id or key).
- **RoleCatalogEntry**: profile copy (id, title, stage, responsibilities, outputs, inputs, limits), capability, status,
  `counts` (state word -> count, sorted by state order), `total`.
- **RoleCatalogSource**: `kind` (None | Session | ComposerSession), `session` id, `label`, `createdAt`.
- **RoleCatalog**: `source`, `entries` (20, contract order), `unknownRoles` (role -> count), `problem` (code + message, empty when ok).

Status rules (FR-004, clarifications): with no work for the role: runnable -> Available else ContractOnly; any open
item -> Assigned; else any succeeded -> Completed; else Skipped. Failed source -> Unknown for every role.
