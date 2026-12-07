# Research: MG-924

## R1. Python semantics that decide bytes
- Decision: port statement by statement, keeping every Python ordering: list order of candidates and voicings,
  `shuffled` (Fisher-Yates from the end with `below(i+1)`), dict insertion order of plant patterns, chords and
  expectations, `sorted` stability, the `for ... break` fall-through in pf.crossed (variables keep the last option).
- Rationale: the draws consume one stream; any order difference changes every later byte.
- Alternatives: re-deriving from theory-fixtures.md: rejected (the bytes are defined by the code, R3).

## R2. JSON bytes
- Decision: build `mg::Json` values and dump them: compact for notes and labels (`dumps` + LF), indent 1 for manifests.
  Integers stay `Int`, beats are `Double` (Python floats print `2.0`, `3.5`; mg::Json prints the same).
- Rationale: mg::Json's canonical form already equals `json.dumps(sort_keys=True)` for ASCII keys and these values.
- Alternative: a hand-written emitter: rejected (two formatters).

## R3. Random stream
- Decision: `mg::RandomStream(seed)` with seed = 20261203 * 10^6 + offset + index; `below` is the same rejection rule
  as stats.RandomStream.below (both ports of the core stream).

## R4. Writers
- Decision: port validity.py's smf_bytes and mgl_text exactly (fixed tempo/meter track, note-off before note-on at
  equal ticks, velocity 80, track names) rather than the product SMF exporter, whose layout differs.
- Rationale: byte identity with the committed .mid and .mgl files; research I1 permits "the SMF/MGL writers".

## R5. Parallelism
- Decision: std::thread workers (at most 4) over chunks of 64 items, results stored by index and assembled in order;
  a shared voicing cache is avoided (per-thread cache) so no lock affects results.

## R6. Independence (I1)
- Decision: fixtures_v1.cpp includes only core headers (json, random, project for sha256) and its own header; the
  detector is the frozen definitions as written in validity.py, not the product checker.
