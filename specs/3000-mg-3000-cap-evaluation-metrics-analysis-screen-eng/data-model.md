# Data model: MG-3000 (in memory only, never stored)

- **SongContext**: `bars` (int, FR-010), `roles` (RoleAccents[]), `keys` (KeyStretch[]), `keyCoverage` (0..1), `metres` (MetreRun[]), `metreCoverage` (0..1).
- **RoleAccents**: `role` (roleName), `tracks` (names in score order), `notes`, `accented`, `accentedShare` (accented/notes), `barsCovered` (bars where a note of the role starts), `coverage` (barsCovered/bars, 0 when bars is 0). Roles in order of first track. Every track's median is its own (FR-002); a role sums its tracks' counts.
- **KeyStretch**: `firstBar` (1-based in JSON), `bars`, `label` (section label, "bars 1-8" for an 8-bar stretch of a song without sections, empty for bars in no section, whose `reason` is "no section"), `key` (e.g. "C major") or null, `reason` ("no notes" when the estimate reports empty, "tied", "no clear key" when it reports a flat distribution, "no section") when the key is null.
- **MetreRun**: `numerator`, `denominator`, `firstBar` (1-based), `bars` (up to the next run, the last one up to the song end, at least 1 when it starts inside the song; runs that start after the song end are listed with `bars` 0).

Rules: shares are rounded to 4 decimals in JSON only; counts are exact. Overlapping sections: a bar counts once for the key coverage, in the first stretch that holds it.
