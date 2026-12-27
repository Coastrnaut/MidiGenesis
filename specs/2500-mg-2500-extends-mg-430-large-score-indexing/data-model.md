# Data model: MG-2500

ActiveTrackEditTiming: case ("notes1m"), notes (1,000,000), active_track (name), warmups (3), edits (20), active {median_ms,
p95_ms, max_ms}, full {warmups 2, edits 5, median_ms, p95_ms, max_ms}, reused {min, max} (expected 6, 6), tracks (7),
comparable (bool), rule (string), error (string | null: stress or scene error code).
