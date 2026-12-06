# Research: E57

## R1 Realisation and scoring
- Decision: realise with `studio snapshot` (plans) or the `lab arm` SMF (stand-ins); read realised key, tempo, metre
  from one `studio adherence` call; judge in Python with R6-007 tolerances (tempo 0.5 BPM, metre exact, key by
  corpus.key_met). Rationale: reproduce writes no file; one realisation must be judged against its own, a deranged and
  every prompt's attributes. Alternatives: one adherence call per (realisation, brief) - 900 calls per random seed,
  same verdicts. Method note.

## R2 Decisive X8 check
- Decision: parsed key equality P-hint vs P-text (constraint_set.key). Rationale: X8's statement is about the parser
  (the hint never changes the key); the realised key of two different realisations may differ for reasons unrelated
  to the parser. Other X8 counts are reported with build-difference notes (the entry expects them to change).

## R3 Derangement
- Decision: Sattolo's algorithm (a uniformly drawn single-cycle permutation, always a derangement) with
  random.Random(20261203). Alternative: rejection sampling of shuffles - also fine, less direct.

## R4 Random valid-plan sampler
- Decision: statement-level sampler over the export (keyword forms TEMPO/KEY/METER/SECTION and the export's example
  `harmony` sentences), kept when `studio reproduce` compiles. Rationale: the export holds EBNF productions with
  example sentences, not a generator; a full EBNF expansion would mostly produce plans the compiler refuses. Method
  note.

## R5 Statistics
- Decision: stats.wilson only (the entry's method); MG-721 helpers not needed.
