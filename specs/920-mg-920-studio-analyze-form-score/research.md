# Research: MG-920

## D1 SMF reading
- Decision: a new byte-level reader with smf.py semantics (skip non-MTrk chunks, running status kept across meta and
  sysex, velocity-0 on = off, FIFO pairing per (channel, pitch), Python tuple sort, sorted metre set).
- Rationale: e02 reads the SMF with smf.py; the product importer (midi/smf.h) builds a Composition with its own pairing
  and track mapping, so channel counts could differ on overlapping same-pitch notes.
- Alternatives: product importer (rejected: not equal by construction); wait for G3's `studio smf` (rejected: G3 runs
  in parallel on disjoint files; the view is small and can be merged later).

## D2 Float order
- Decision: replicate CPython 3.12 `sum` (int 0 start, Neumaier compensation for floats, compensation added once if
  non-zero and finite) and plain addition where e02 uses `+=`; same `log1p`/`sqrt` (UCRT on Windows for both).
- Rationale: byte-identical results are the acceptance (equivalence-checklist condition 5); `sum` in 3.12 is not plain
  left-to-right addition.
- Alternatives: plain summation within Track B tolerances (rejected: Track C wants identical where possible, and label
  decisions at cosine 0.95 or novelty ties could flip).

## D3 Ties
- Decision: peaks stable-sorted by (novelty desc, bar asc); best earlier segment = first maximum of cosine.
- Rationale: Python `sorted` with key (-nov, t) and `max(range(i), key=...)` semantics.

## D4 Target tokens
- Decision: per character, comma-separated, or `-` (empty); exact comparison.
- Rationale: CLI-friendly, covers e02's name lists; normalisation stays with the caller (spec Clarifications).

## D5 Oracle and equivalence
- Decision: compute expected values with the unchanged e02 functions on D/S inputs (genre fixtures realised by the real
  studio at seed 1, their e02 `flat` rewrites, synthetic SMF), store them as fixtures with the realised SMF sha256,
  and compare in `cli.r7_form_score`; the full comparison is in equivalence.md.
- Rationale: T1 oracle independence (expected values from an independent implementation, not a C++ round trip);
  condition 9 (real studio SMF in the tests).
