# Data model: MG-921

- **Result** `mg.seam_table/1`: `plan` {file, sha256}, `mode`, `seeds` [int], `records` [Record], `mg766_check`
  {transition_off_mode null, transition_counts "absent", mechanical "not available", reason}.
- **Record**: `schema`, `seed`, `engine_mode`, `realisation` {source mgl_plan, seed, engine_mode, humanize off|on, groove,
  notes_sha256}, `smf_sha256`, `assert_ok`, `notes_sha256`, `smf_notes_match`, `identity_same`, `identity_check`
  ("holds by construction" | "computed"), `overlap_rewrites`, `scope`, `default_scope`, `sep1`, `boundaries` [Row],
  `metrics` {id: number}, `transition_counts` null, `track_notes` {track name: notes sha256}, `transition_fallback`,
  `density_problems` [text], `mg766_differs` null, `mg766_reason` text|null, `summary` {rate, undefined, hits,
  undefined_n, n, pitch_jump_semitones, density_step_signed, density_step_abs, harmonic_continuity}.
- **Row**: `index`, `section_before`, `section_after`, `subtype` text|null, `hit` 0|1, `defined`,
  `pitch_jump_semitones`, `harmonic_continuity`, `density_step_signed`, `density_step_abs` (number|null).
