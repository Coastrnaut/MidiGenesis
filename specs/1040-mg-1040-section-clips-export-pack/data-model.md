# Data model: MG-1040
- **ClipRequest**: name (non-empty, unique after safe-name), start_bar (>= 1), bars (>= 1), section (optional label).
- **Clip record (stems.json v3 `clips[]`)**: name, folder, start_bar, bars, start_tick, end_tick, length_ticks,
  files [{track, file}], empty [track], pickups [{track, pitch, start, end}], tails [{track, pitch, start, end, cut_end}],
  sustain [{track, edge: "start"|"end", tick}], controller_state [{track, controller, value}].
- **Refusal**: `production.clip_range` with clip name and reason (start, bars, end, section, duplicate).
