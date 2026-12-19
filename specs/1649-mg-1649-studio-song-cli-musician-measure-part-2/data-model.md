# Data model: dead sections

`song.dead_section` finding (shared findings form): severity `advisory`, status `violated`, requested `a sounding part`,
actual `no part sounds`, evidence `notes`, location {track -1, position, start_tick, end_tick, section}, message
"bars A..B (N bars): no part sounds", extra {first_bar (1-based), bars}.

Result: findings form plus `bars_examined` (bars from 1 to the bar holding the last sounding tick, the end of the last sounding note minus one).
