# Data model: E03 and E64 migration (MG-938)

## steps.json (shared schema mg.entry.steps/1, design D2)

- `run_id`, `entry`, `context` {seeds, fallback_active, dry_run, overrides?}.
- `calls[]`: {call (MG-909 call number), unit, arm, seed, step}.
  - E03 steps: `catalog`, `plan_set` (unit = `<song>`, arm = param or `cross`, level or `T/E`), `export`, `dump`.
  - E64 steps: `catalog`, `cards`, `analyze_plan`, `export_project`, `export_smf1`, `export_smf2`, `analyze_project`,
    `analyze_smf1`, `analyze_smf2`, `dump_smf1`, `write_identity`, `analyze_identity`, `perturb`, `analyze_cell`.

## E03 records (unchanged from the old script)

- Cell status: `observed`, `excluded:timeout`, `excluded:exit N`, `refused:exit N`, `no_output`, `no_measure`.
- Coverage row: {param, song, level, seed, status} (cross: level `T<t> E<e>`).
- Unit row: {param, song, rho (round 9, undefined -> 0.0), undefined, probe, dead_zones [{seed, levels}], pairs}.
- per-song.json: {seeds, units}.
- result.json: outcome, reason, primary {metric, estimate, estimate_param, interval, interval_method, p_raw, test,
  sided, n, mde, mde_unit, by_param}, secondaries[], secondary {rt_c16_2, no_effect_share, interaction}, or the
  not_estimable form with coverage.

## E64 records (unchanged)

- perturbations.json: {seed_base, rng, kinds, format_loss_rule {text, card_input_pattern, card_fields, card_inputs,
  card_inputs_status}}.
- Cell: {song, arm, status, kind?, level?, strength?, notes_changed?, moved?, change?}; null cell adds moved_project,
  moved_smf, format_loss, moved_crossing, writer_moved.
- cells.json: {perturbations_sha256, cells (without change)}.
- result.json: primary {metric, estimate, moved_metrics, invalid_until_fixed, n_songs, mde}, secondary {graded,
  unexpected, format_loss, format_loss_rule (+ perturbations_sha256), writer_moved, notes}, coverage, outcome, reason.

## Constants (describe, mg.entry.describe/1)

- E03: SONGS, SEEDS, SONG_DIR, GRID, PARAMS, CROSS, THRESHOLD, ALPHA, DEAD_ZONE_UPHELD, SWING_PROBE, DRUM_PROBE,
  DRUM_CHANNEL, RAW_TABLE_NOT_REPRESENTABLE. Overridable in test mode: SONGS, SEEDS, PARAMS (levels), CROSS.
- E64: SONGS, SEED, SONG_DIR, DRUM_CHANNEL, CARD_INPUT, KINDS. Overridable: SONGS, KINDS.
