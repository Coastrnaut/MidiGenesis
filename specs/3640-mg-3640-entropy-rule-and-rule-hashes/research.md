# Research: MG-3640

## R1 Interval definition (amended 2026-12-17, decision 160)
- Decision: E1 is the scorer's CHART term `melody.interval_entropy` (13 bins with 12+ shared, bits / log2 13, unknown
  under 4 intervals) read from the suggest output; bits = E1 x log2(13) reported beside it.
- Rationale: decision 160 names the analyzer's term, and Music's ent160.py reads that same term; one implementation
  means no drift (148-s006: -0.5337502738907679 from both).
- Alternatives: raw uncapped bits on the MIDI lead track (first draft; rejected by the lead's correction); a Python
  mirror of the analyzer (rejected: a second implementation of a scorer term).

## R2 Registration time
- Decision: built-in/`--grandfathered` list first, then step.json in the final MIDI's folder (matched by MIDI hash and
  step id), else new.
- Rationale: Music's store keeps `store/<title>/<step>/step.json` with `utc` beside `song.mid`, so the record travels
  with the pinned pair; matching the hash keeps a stale or foreign record from deciding. Unknown means new: a guard
  should block when provenance is missing.
- Alternatives: a `--step-registry` root argument (extra plumbing for the same file); a registry-wide index (none exists).

## R3 Rule hashes
- Decision: per rule, SHA-256 (review-serve `bytes_hash`) of the concatenated `inspect.getsource` text of its functions,
  plus `file_hash` of accept.py and review_evidence.py.
- Rationale: function-level hashes show which rule code changed between two verdicts; file hashes pin everything else.
- Alternatives: git blob ids (need git at run time, rejected); one hash of everything (cannot tell which rule moved).

## R4 E1_SINCE
- Decision: 2026-12-17T17:00:00Z constant; the 8 strict steps were registered 01:07-03:10 UTC that day.
