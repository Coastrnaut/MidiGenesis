# Data model: MG-4163

Diagnostic (existing): severity Warning, code `score.overlap_across_tracks`, message, trackId = the later note's track, noteId, tick = its start.
Finding (existing): code form.extra_bars, location = the ringing note, requested "W bars", actual "N bars".
ImportWarning (existing struct): code `import.track_split_by_channel` (track = file track, tick 0) or `import.tempo_inside_bar` (track -1, tick = the change), value empty; both listed by isOpenNote.
