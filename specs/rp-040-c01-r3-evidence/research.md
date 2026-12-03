# Research: Evidence C01-R3 (RP-040)

## D1 Music Atelier directness
- **Decision**: direct if Sec 4.3 shows repeated LLM runs from identical intent and reasoning giving different ABC
  output; limitations state idea-level measurement, one worked example (11 runs), unknown sampling settings.
- **Rationale**: Umbrella definition (mechanism tested in LLM music generation).
- **Alternatives**: indirect because idea-level (rejected: the mechanism is "outputs vary", which it shows).

## D2 Search trail
- **Decision**: At least 6 new queries, OpenAlex (title/abstract search, `publication_year:2023-2026`, `per-page<=10`)
  and Crossref (`query.bibliographic`), covering synonyms: run-to-run variability, reproducibility, nondeterminism,
  sampling variance, repeated generations, consistency; objects: symbolic music, ABC notation, MIDI, LLM
  composition; plus one forward-chaining step (OpenAlex `cites:` on Atil et al.) filtered for music. Prior scout and
  ev2-a queries (5) are referenced, not recounted.
- **Rationale**: FR-011 and the umbrella no-direct closure rule; robustness if re-review downgrades Music Atelier.
- **Alternatives**: Rely on scout's 4 queries (rejected: one source only).

## D3 Yuan et al. label
- **Decision**: set `directness: indirect` with a screening note "aligned with review-round2-C01-C02-C03-C17".
- **Alternatives**: leave as is (rejected: contradicts matrix and review).

## D4 Note structure
- S1: hosted APIs vary at temperature 0 and fixed seed (Atil, Ouyang). S2: mechanism is FP non-associativity across
  serving setups (Yuan), and the same happens in LLM symbolic music where realisation of identical reasoning varies
  across 11 runs (Music Atelier). S3: hence repeatability of note-level output has to come from a downstream seeded
  stage — a design property tested in X1, not a literature finding. S4: concession — local FP32 greedy decoding is
  near-deterministic, and the only music evidence is one idea-level example with unstated sampling settings.
