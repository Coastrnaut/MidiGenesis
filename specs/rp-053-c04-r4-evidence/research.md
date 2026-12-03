# Research: Evidence C04-R4

Pre-check (2026-12-03, read-only): the 4 candidates' `cache_sha256` match files in `docs/pdf/` (STALE ->
`arxiv-2609.25396.pdf`; RoCo -> `arxiv-2307.04738.pdf`; HMAS -> `arxiv-2309.15943.pdf`; CodeCRDT ->
`arxiv-2510.18893.pdf`). The log already holds 2 music queries for C04-R4 (OpenAlex: multi-agent music arrangement
conflicts; RoCo). Current links: NP-Bench (counted, direct), Brun (counted), Cassandra and TeamWATCH (partial, not
counted); contrary: failure attribution (Zhang et al.), Cassandra, NP-Bench sequential tie.

## D1 Identity
- **Decision**: Crossref for STALE (EXPRESS 2026 DOI; fall back to arXiv via OpenAlex and record as preprint if the
  DOI does not resolve), RoCo and HMAS (ICRA 2024); OpenAlex for CodeCRDT (arXiv).

## D2 Bearing
- **Decision**: STALE → link (contrast half; informed arm via oracle message, in limitations); RoCo, HMAS → indirect
  links (plan checks before execution expose collisions); CodeCRDT → contrary (shared claimable state prevents textual
  but not semantic conflicts, 5-10% unseen).
- **Alternatives**: CodeCRDT as a limiting link (rejected: its main bearing is that declared claims miss semantic
  conflicts, which cuts against "exposes conflicts").

## D3 Reviewer fixes
- **Decision**: Cassandra and TeamWATCH to `removed_links` with the round-2 reasons; Cassandra keeps its single
  contrary entry; NP-Bench Sec 6.1 tie stays as contrary (verify locator).

## D4 Directness
- **Decision**: STALE labelled as NP-Bench was (parallel LLM agents); report the umbrella mismatch to the lead.

## D5 Music no-direct trail
- **Decision**: >= 4 more queries so the trail has >= 6 over >= 2 sources: OpenAlex "multi-agent music generation
  track conflicts scheduling", OpenAlex "collaborative music composition merge conflicts version control", Crossref
  "multitrack music generation agents coordination", Crossref "parallel composition agents conflict detection".

## D6 Argument note
- **Decision**: <= 4 sentences: NP-Bench (single-author preprint, scripted tier by construction, live arm bundles
  timing with contract information) is the only test of scheduling itself; Brun and STALE show unscheduled conflicts
  stay unseen; robotics plan checks are analogues; concede the sequential tie, CodeCRDT's unseen semantic conflicts,
  and that scheduling is a precondition for clean parallel integration, not evidence of a multi-agent benefit.
