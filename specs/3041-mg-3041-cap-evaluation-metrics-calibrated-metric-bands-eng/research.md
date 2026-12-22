# Research: MG-3041

- Decision: per-role value = what `analyze --all` lists for a role-only song. Rationale: product-facing and checkable by a person; `--all` overlays four baseline entries read as v1 (MG-3527, main.cpp:983-1011), so using `registryReport` alone would disagree with the listing for those four. Alternative: registry values only (rejected: two different numbers for one id).
- Decision: move the `--all` assembly into `listedMetricValues` in core. Rationale: one place; the existing goldens (`cli.r6_studio_analyze_seeds`) prove the refactor keeps bytes. Alternative: duplicate the lambda in main.cpp (could drift).
- Decision: role-only song keeps every song-level field and drops other tracks. Rationale: harmony and form metrics read chords and sections; dropping them would change meanings.
- Decision: no per-role bands. Rationale: bands need per-role reference statistics (MG-273 calibration set is song-wide); a new band set is something the CHART or ranges could read, so it needs research or owner ruling (decision 325).
- Decision: `--melody-track`, `--weights`, `--brief` do not apply per role. Rationale: they name song-wide things (a track, a genre); the role entry says "default rules".
