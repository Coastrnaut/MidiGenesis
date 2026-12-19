# Quickstart: song-level theme stream

1. Build `song_theme_stream_check` and `midigenesis` (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^mgl\.compile\.song_level_theme_stream$"` → expect `song_theme_stream_check: OK`.
3. Manual: `midigenesis mgl compile plan.mgl --out out.mid --song-theme` → stderr lists `phrase structure:` lines;
   without `--song-theme` no such lines and the MIDI bytes equal a compile before the feature.
