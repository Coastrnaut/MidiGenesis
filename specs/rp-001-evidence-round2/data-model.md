# Data model: Evidence round 2

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`. Additions in **bold**.

- **Reason** (`reasons[]` in `lit/C##.json`): id, text, revised_text, status (supported|narrowed|replaced|blocked),
  links[], contrary[], note, **argument_note** (<= 4 sentences: joint entailment + strongest counterevidence answered
  or conceded), **no_direct_search** (list of query refs when no direct link found).
- **Link**: work_key (unique per reason; preprint+published count once), title, authors, year, venue, doi/arxiv,
  url, version, access (full_text|abstract_only), locator, finding, entailment, context (incl. method), limitations,
  directness (direct|indirect), counterevidence, cache_sha256 (required to count), **source_url**.
- **Review** (`lit/review-*.json`): reason, work_key, identity_ok, locator_checked, finding_accurate, verdict,
  directness, notes. Counts iff all ok and verdict = supports.
- **Ledger task** RP-038..RP-117: status pending → in_progress → done | blocked; evidence = paths; final counts.

State: link proposed → reviewed → counted | rejected. Reason: thin (<3) → target met | closed-with-search-trail | blocked.
