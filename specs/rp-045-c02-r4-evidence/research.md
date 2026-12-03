# Research: Evidence C02-R4

## R1. Cached copies

- **Decision**: Use `docs/pdf/arxiv-2310.08118.pdf` (sha256 prefix 56495b52), `arxiv-2405.20625.pdf` (972d77dc) and
  `arxiv-2305.14909.pdf` (4f0e4581). All were present on 2026-12-03 and match the scout records; full hashes are
  re-checked at implementation.

## R2. Identity

- **Decision**:
  - 2310.08118 and 2405.20625: OpenAlex plus the arXiv listing. Check whether a published version exists (for example
    a workshop); if so, record it and prefer it.
  - 2305.14909: the Crossref DOI 10.52202/075280-3459 (NeurIPS 2023 proceedings). Record the resolved title, authors
    and pages, keep the arXiv ID as alternative, and map the locator to the arXiv copy read.
- **Rationale**: Preprint and published count once; the published version is preferred (worker brief).

## R3. Directness and halves

- **Decision**: All three are indirect (non-music planning). The halves they support:
  - Stechly: both halves. The LLM verifier accepts invalid plans; external VAL backprompting reaches 88% vs 55%.
  - LLM-Modulo: the feedback half. Rule-based critics raise the pass rate from 4.4% to 20.6%. Some critics are
    model-based, and the entailment says which.
  - Guan: the feedback half. Validator and expert feedback correct GPT-4's PDDL errors, and VAL backprompting raises
    success.
- **Rationale**: Spec FR-011.

## R4. No-direct search

- **Decision**: New queries, at least 3:
  - OpenAlex: "LLM symbolic music generation verifier feedback constraint"
  - OpenAlex: "large language model composition plan validation music theory checker"
  - Crossref: "language model music generation self-correction external feedback"
  - optional WebSearch: "LLM music plan validator repair"

  Earlier targeted queries are taken from `search-log-C02.jsonl` and listed with their dates. The conclusion names
  Dai et al. 2026 (arXiv 2607.11334) as the closest work and says it is partial: the mechanism is not isolated, and
  repair did not raise the independent check.
- **Rationale**: Shared rule: at least 6 queries over at least 2 sources. Representativeness requires seeking
  disconfirming music work.
- **Alternatives considered**: Count Dai 2026 as direct. Rejected because the reviewer verdict is partial.

## R5. Note content

- **Decision**:
  1. First half: Valmeekam 2023 and Huang 2024, plus Stechly as provisional support.
  2. Second half: Kamoi's survey of external feedback, plus LLM-Modulo and Guan as provisional support.
  3. Concession: Self-Refine improves constrained generation, and self-correction works on verifiable tasks (Kamoi
     Sec 5.1).
  4. Concession: most of the evidence comes from one group, and no countable music study exists (Dai 2026 is partial).

## Round 5 results (review-round5-C02, 2026-12-03)

- Stechly: detailed feedback (83-87%) beat resampling 68% in Blocksworld, binary 60% did not; timeout Sec 5 (PDF pp.7-8); propagated to argument_note, R4-F3, must_answer and node. SIMMER locator Sec 5.4; argument_note precision (latent and total failures). Dai 2026 music_domain true. R4-F1, F2, F7, F9 updated. Counts: R4 7 counted, 6 direct (with review-round5).
