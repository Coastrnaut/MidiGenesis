# Data model: MG-3043

PartCoverage: `part`, `role` (roleName), `notes` (int), `barsSounded` (int, 0..songBars), `state` ("playing" | "stray" | "silent").
- silent: notes == 0. playing: barsSounded >= 2, or songBars == 1 and barsSounded == 1. stray: otherwise (notes > 0), including every note of length 0 (barsSounded 0).
- A note with duration > 0 sounds in bar b when `start < barToTick(b + 1)` and `start + duration > barToTick(b)`, for b in 0..songBars-1.
CoverageReport: `songBars` (int), `parts` (score order), `playingParts`, `partCount`, `full` (= playingParts == partCount), `roles` [{role, parts (names), state = best of playing > stray > silent}] in TrackRole order; `empty()` = no parts.
