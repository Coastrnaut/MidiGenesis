# Research: MG-1298

## R1 Letter-case rule
- Decision: Unicode simple case folding (one code point to one code point) for U+0000..U+058F, no normalization, via
  MG-1328's `text_fold.h`.
- Rationale: covers the scripts of the planted variants (accented Latin, Greek, Cyrillic); a superset of the ASCII rule,
  so MG-450's results are kept; mg_core cannot use ICU or Qt.
- Alternatives: full folding (ß → ss) - one-to-many breaks predictable substring positions; Qt `toCaseFolded` - not
  allowed in mg_core.

## R2 Duplicates
- Decision: entries whose stored `briefJson` is byte-identical are duplicates; each is matched, listed and erased.
- Rationale: the acceptance seeds duplicate entries; erasing one copy and leaving the other would leave the word.

## R3 Stale preview
- Decision: fingerprint = SHA-256 of the ascending matched sequence numbers joined by ","; the erase recomputes it in its
  write transaction.
- Rationale: detects a new match or an entry erased by another path between preview and confirm without storing the
  preview.

## R4 Note-event comparison in the check
- Decision: before/after lists of every revision's envelope hash and decoded notes (track id, pitch, start, length,
  velocity) for every branch, plus every event, decision, session and audit row count and hash, via the store reader
  (as `songFingerprint` in tests/core_standalone/composer_history_check.cpp:34 does, extended to all revisions).
- Rationale: the acceptance's "compare workspace note events before and after".

## R5 Plant
- Decision: the check runs a planted ASCII-only matcher (`lowerAscii` substring, the MG-450 rule) through the same
  preview-and-erase flow; afterwards a "ZOË" entry still holds the word, and the check asserts the plant leaves it (plant
  detected).
