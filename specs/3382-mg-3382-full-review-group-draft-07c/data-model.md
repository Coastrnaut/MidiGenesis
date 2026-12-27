# Data model: local_summary (combined mode only)

One entry per screened reference, source order:
- `source` (label), `global` {`value`, `threshold`, `threshold_status`, `note` (only when no top-line rows)}
- `status`: local_under_global | global_and_local | global_only | no_local_match
- `maximum_run` {`notes_equal`, `notes_changed`, `beats`, `song_bars` [a, b], `reference_bars` [a, b]} (absent without passages)
- `places` (int), `total_equal_notes` (int), `places_listed` [{`song_bars`, `reference_bars`, `notes_equal`}],
  `places_dropped` (int)
- `statement` (one line)
