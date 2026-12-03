# Data model: RP-164 (X8)

- **RecordedCell** (from `cells.jsonl`): provider (claude|qwen, from run dir), arm, prompt, seed, status (ok|failed),
  mgl_sha256, midi_sha256, model. A4 rows: not realisable (not_estimable).
- **PlanRow** (`rows.jsonl`, one per plan file; 183): provider, arm, prompt, seed, plan_sha256 (= recorded
  mgl_sha256 check), validate_rc, compile_rc, compile_notes (full), midi_sha256_a, midi_sha256_b, identical_bytes,
  identical_events, summary (common.summary), rt_ok, rt_identical, rt_events, rt_events_rt, rt_preserved_fraction,
  rt_overlap_warnings; derived by x8_analyze.py (not stored by the run): census {recorded, cli_v2, py_v2_matches_cli, py_v1, overlaps, status
  (identical|drift|not_comparable), reason}.
  State: file → validated (accepted|rejected) → realised (ok|failed) → roundtripped.
- **ProxyRow** (`proxy_rows.jsonl`): arm (P-text|P-hint), prompt, seed, rc, preset_line, summary, mid_sha256.
- **PromptAttributes**: prompt, tempo_hint, tonic_pc, mode (major|minor|mixolydian|null), metre (string|null),
  genre_hint, genre_is_preset.
- **ScoreCell**: arm, prompt, seed, realised (bool), sat_tempo, sat_key, sat_metre (null when not stated), sat_genre
  (null when not scorable).
- **PairTable**: provider, llm_arm, proxy_arm, attribute, seed, set (ITT|PP), n, both, llm_only (b), proxy_only (c),
  neither, mcnemar_p.
- **ConstructTable**: construct → per arm {plans_using, plans, share}.
