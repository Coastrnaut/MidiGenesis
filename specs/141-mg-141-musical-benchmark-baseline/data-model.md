# Data model: MG-141 (`docs/benchmarks/round1-baseline.json`)
- `schema`: "midigenesis.benchmark-baseline", `version`: 1, `snapshot`: "6de8bf2", `seeds`: [2026, 7, 99]
- `preset_ids` (10), `metric_ids` (39), `strategy_ids` (118): frozen identifier lists
- `songs[]`: {preset, seed, midi_sha256, bars, notes_by_role{role:count}, metrics{id: "0.123456" | "unknown"}, composite "0.xxxxxx", coverage "0.xxxxxx"}
- `reference`: same shape for progressive_trance, 128 BPM, D minor, seed 2026
- `strategies[]`: {id, role, fingerprint, notes, pc_hist[12], pitch_min, pitch_max, mean_abs_interval, ioi_hist[8]}
