# Data model (RP-187)

- **Citation**: file (repo-relative), offset, token (7-40 lowercase hex), old full id (unique prefix match), new full
  id; replacement = new id[:len(token)]. Never persisted in the repository.
- **Exempt file**: path, reason (`frozen`, `pinned-by-engineering-check`, `lead-owned`, `parallel-feature`,
  `derived-from-pinned`), count of places, count of distinct ids.
- **Recorded hash**: recording file, recorded file, rule (raw sha256, LF sha256, git blob id), status (current,
  snapshot, frozen).
- **Report** (status.md): counts per category, check results, last commit; see contracts/report.md.

Validation: every replacement keeps token length; a token matching 0 or 2+ old ids, or any new id, is never replaced.

## Status report contract (status.md)

Counts only, never an old-to-new pair: `replaced` (places, distinct ids, files changed); `left` (per exempt file:
path, places, reason); `checks` (validate_round6.py errors and entry count, decision-rules sha256, generator twice
byte-identical, pinned outputs byte-identical, rp167_check.py errors, audit pin equality, recorded-hash search after
the change); `notes` (paths of the two dated notes and the manuscript sentence); `engineering` (message: map no longer
needed by research; citation-integrity snapshot is pre-RP-187).
