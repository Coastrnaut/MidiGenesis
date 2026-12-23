# Data model: MG-4159

- **Merge report** (`studio branch merge --json`, unchanged fields): `taken` (items), `conflicts` (kind, identity,
  reason), `left_out` (part, reason). New: `nothing_taken` (bool).
- **Item names**: `chord:<start tick>`, `section:<start bar>`, `constraint:<id>`, `setting:<metadata key>`, besides
  today's `note:`, `track:`, `tempo`, `key`, `metre`, `motif:`, `region_lock:`, `engine_record:`.
- **Left-out reasons**: `outside_scope`, `both_changed`, `locked` (MG-3563), and today's `metre_not_merged`,
  `lock_not_merged`, `engine_record_lost`.
- **Settings**: every metadata key except `engines.bars.*`, `preview.sound.*`, `locks.regions`, `merge.numbers`,
  `mgl.plan`, `workspace.projectId`; a key present on one side and absent on another is a change.
