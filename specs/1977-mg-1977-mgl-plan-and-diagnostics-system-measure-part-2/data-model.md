# Data Model: Plan artist-name scan (MG-1977)

- **ArtistDenyList**: list of strings (entries). Built by `artistDenyListFromText(text)`: one entry per line, trimmed,
  blank lines and `#` lines skipped, entries shorter than 2 characters dropped. Never stored or logged.
- **ArtistHit**: `line` (1-based line of the plan text), `matched` (the plan's own text at the match, at most 80 bytes),
  `phrase` (true for an imitation phrase, false for a list entry).
- **PlanCheckOptions.artistDenyList**: the list for one check (default empty: phrases only).
- **Reason** (existing PlanReason): code `plan.artist_reference`, where `line N`, message, hint.
