# Research: Argument node C01 (RP-118)

## D1 Final wording
- **Decision**: One claim, two clauses. Primary: for general-purpose LLMs, an explicit typed plan gives checkable
  attribute targets and detectable malformed output, which the literature associates with higher attribute adherence
  than direct note writing (one small preprint comparison). Secondary: a seeded deterministic compiler keeps a fixed
  plan's realisation repeatable and region-scoped regeneration keeps edits local (system property, X1).
- **Rationale**: Matches `lit/C01.json` revised_claim and the round-2 review; avoids using R3/R4 for adherence.
- **Alternatives**: Split into two claims (deferred to the lead, recorded as an open item).

## D2 Warrant
- **Decision**: "C01, because explicit attributes are followed targets (R1), typed output makes invalid content
  detectable and, by constrained decoding elsewhere, preventable (R2), hosted LLM output varies across runs so
  repeatability must come downstream (R3), and span regeneration leaves context fixed (R4); R1+R2 carry adherence,
  R3+R4 carry the secondary clause."

## D3 Strongest counterargument
- **Decision**: Register entry C01: adherence comes from domain training, not planning (ChatMusician 99.6%
  parseable; Text2midi beats two-stage MuseCoco on tempo/key). It would defeat R1 and R2 if true; music evidence.
- **Response**: Concede for fine-tuned models; rebut only in scope — the claim concerns general-purpose LLMs without
  music fine-tuning; concede the format-cost trade-off (Tam et al.) and the missing compiler test.

## D4 Experiments
- X1 (RQ20): 72/72 and 60/60 identical for fixed build, input, seed, one machine → for the secondary clause.
- X2 (RQ01/RQ17): ties on tempo, key, metre (ceiling); genre 24/24 vs 6/24 exploratory, from the offline parser not
  an LLM → limit, not confirmation.
- X3 (C03/C16), X4 (C07), X5 (C08), X6 (C13), X7 (C14): not bearing.

## D5 Edges (to confirm against current claim texts)
- C01 supports C17 (section plans are a plan layer; C17's revised text relies on explicit plans).
- C01 supports C15, C16, C18 only where their revised text relies on an explicit plan/attribute layer; otherwise
  dropped with reason.
- C01 (secondary clause) supports C20 (deterministic offline path, X1).
- C01 qualified by C03? No: C03 is a sibling in P1 (procedural engines realise the plan) → "C03 supports C01's
  compiler premise" checked against C03 text.
- C01 R4 relates to C07 (edit locality vs transactional safety): "qualifies" (locality of regeneration is not
  transactional safety).
- C02 (hierarchical plans) is a sibling; edge only if non-circular.
