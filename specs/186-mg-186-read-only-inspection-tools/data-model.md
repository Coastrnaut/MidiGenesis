# Data Model: MG-186

- **Target**: `session_id` (`^s_[0-9a-f]{32}$`), `project_id` (`^p_…$`), optional `candidate_id` (`^c_…$`) → in-memory
  `mgl::Project` (plan + score) and its revision. Read only.
- **Page**: `offset` (int >= 0, default 0), `limit` (1..max, default 100 for notes, 50 otherwise) → result `offset`, `limit`,
  `total`, `next_offset` (int, `-1` = end), `items` (array, <= limit).
- **Summary**: `revision`, `title`, `key` {`tonic`, `scale`}, `bpm`, `meter` {`numerator`, `denominator`}, `ppq`, `bars`,
  `end_tick`, `seed`, `counts` {`tracks`, `sections`, `chords`, `motifs`, `notes`, `key_changes`}, `tracks[]` {`name`, `role`,
  `channel` (1..16), `program`, `engine`, `notes`, `low`, `high` (-1 when empty), `locked`, `muted`}, `candidate` (bool).
- **Section item**: `index`, `label`, `type`, `start_bar` (1-based), `bars`, `energy`, `tension`, `locked`.
- **Note item**: `id`, `start`, `duration`, `end`, `bar` (1-based), `tick_in_bar`, `pitch`, `velocity`, `articulation`,
  `locked`.
- **Chord item**: `index`, `start`, `duration`, `bar`, `symbol`, `roman`, `root`, `pitch_classes`, `bass`, `locked`.
- **Motif item**: `id`, `degrees`, `durations`, `provenance` (<= 512 bytes) plus `themes[]` from the plan: `name`, `motif`
  (pitch names), `rhythm` (duration strings), `development`.
- **Engine record**: `id`, `name`, `version`, `category`, `roles[]`, `description` (<= 512), `params[]` (names).
- **Metric record**: `id`, `family`, `category`, `kind`, `units`, `direction` (<= 512), `scope`, `target_low`, `target_high`,
  `baseline`.
