# Data model: Diversity-preserving candidate selection (MG-764)

- **ArchiveSettings**: size (int, 1..16, default 4), lambda (0..1, default 0.7), threshold (0..1, default 0.6),
  recurrenceCeiling (optional 0..1), greedy (bool, default false).
- **ArchiveEntry**: index (into the input pool), revision, satisfied, hardTotal, chebyshev, admitted (`best` | `mmr`),
  mmr (score, 0 for best), maxSimilarity (to songs kept before it; 0 for best).
- **ArchiveRejection**: index, revision, code (`orch.auto.select.recurrence` | `near_duplicate` |
  `similarity_unknown` | `archive_full` | `duplicate_revision`), similarity (when known).
- **ArchiveReport**: entries (best first), rejected (input order), similarities (pairwise among entries, i<j), settings;
  `toJson()` with sorted keys.
- State: the selector holds the archive's candidates between calls of one run; nothing is persisted.
