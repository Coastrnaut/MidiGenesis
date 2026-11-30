# Data Model: MG-191

- **Target** (MG-186): `session_id`, `project_id`, `candidate_id`? — for `arrangement.roles|density|orchestrate`.
- **arrangement.roles** → `parts` [{`index`, `name`, `role`, `engine`, `notes`, `low`?, `high`?, `lane` {`low`, `high`,
  `density`} | null, `out_of_lane`, `muted`, `locked`}], `roles` (distinct role names), `role_count`.
- **arrangement.density** → `sections` [{`label`, `start_bar`, `end_bar`, `bars`, `beats`, `parts` [{`name`, `role`, `notes`,
  `notes_per_beat`}], `active_roles`}] (sections paged: `offset`, `limit` 1..64 default 32).
- **arrangement.orchestrate** → `parts` [{`name`, `role`, `pitches_moved`, `notes_thinned`}], `skipped_locked` [names],
  `clashes_before`, `clashes_after`, `revision` (unchanged), `changes` (total).
- **arrangement.templates**: `family`? (live family names), `offset`, `limit` 1..50 (default 20) → page of {`id`, `name`,
  `family`, `aliases`, `meter`, `tempo`, `sections`, `total_bars`, `minutes`}.
- **arrangement.sections**: `template` (1..64) | `spec` (1..2048), `tempo` 40..200 (default template tempo or 120) → `sections`
  [{`label`, `type`, `start_bar`, `end_bar`, `bars`, `energy`, `roles`}], `total_bars`, `beats`, `minutes`, `meter`, `source`.
- **arrangement.transition**: MG-187 context + `kind` fill|pickup|riser|bridge (default fill), `boundary_bar` 2..1001,
  `window_beats` 1..16 (default 4), `next_key` {tonic, scale}? → `notes`, `window`, `dropped`, `provenance`.
- **arrangement.apply**: target + `base_revision`, `changes` 1..16 [{`track` 1..64, `mute` boolean?, `program` 0..127?,
  `channel` 1..16?, `transpose` −48..48?, `velocity_offset` −126..126?}] → candidate ids, revisions, `notes_modified`, `scope`
  {`declared`, `changed`, `unchanged`}, provenance (transaction).
