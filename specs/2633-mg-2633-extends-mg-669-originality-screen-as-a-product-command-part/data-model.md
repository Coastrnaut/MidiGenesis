# Data model: MG-2633

- voice_locations: {tolerance {pitch, rhythm, voices, min_notes, mismatches}, entries[], dropped}
- entry: {source, song {track, voice, start_tick, end_tick, bars [first, last]}, reference {same fields}, notes}
- representation entry adds: located (bool), located_reason (string, only when false)
