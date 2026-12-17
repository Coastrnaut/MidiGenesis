# Research: MG-3640

## R1 Interval definition
- Decision: top note per onset, absolute semitone differences, uncapped, rests ignored, base-2 Shannon entropy.
- Rationale: the simplest reasonable choice the owner asked for; unsigned sizes match the analyzer's notion of interval
  size; base 2 gives bits so "0.2" has a fixed meaning.
- Alternatives: signed intervals (doubles the alphabet, penalizes contour symmetry changes, rejected); capping at 12 and
  normalizing like `melody.interval_entropy` (rejected: a normalized value would change the meaning of 0.2, and an
  independent raw measure is easier to audit).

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
