# Research decisions: RP-058 (C06-R1)

## D1 Verification order
- **Decision**: identity (OpenAlex by arXiv/DOI, Crossref for DOIs) → cached PDF in `docs/pdf/` and sha256 compare →
  read the locator in extracted text → merge.
- **Rationale**: cheapest failure first; the lead's brief requires all three before merging.
- **Alternatives**: trusting the scout's verification (rejected: brief demands own check).

## D2 Directness
- **Decision**: umbrella definition. Saunders et al. (summarisation critiques, no music) → `indirect`, scout's
  "direct" kept in `scout_directness`. Counted Self-Refine/CRITIC labels untouched, flagged to the lead.
- **Rationale**: spec clarification 1-2; counted links keep their verdicts unless flagged.

## D3 Fourth link
- **Decision**: merge Saunders et al. if verified, as a different method (critique-conditioned vs direct refinement
  comparison).
- **Alternatives**: screen out as redundant (rejected: it is the only link isolating critique content).

## D4 Contrary placement
- **Decision**: Valmeekam et al. → `contrary` with its bearing; the note concedes, with Stechly et al., that much of the
  gain can come from a sound verifier plus retries.

## D5 No-direct search trail
- **Decision**: >= 6 queries over >= 2 sources (OpenAlex + Crossref or arXiv listing via OpenAlex), e.g. "LLM music
  generation feedback revision", "symbolic music self-refine", "music critique LLM iterative refinement", "MIDI
  generation feedback loop LLM", "music language model self-correction", plus one chaining step (works citing
  Self-Refine with music in title). Each logged; any hit screened.
- **Rationale**: umbrella FR-002 closure rule.

## D6 Argument note
- **Decision**: <= 4 sentences: (1) joint entailment from Self-Refine, CRITIC, Self-Debug and Saunders et al.
  (pending re-review); (2) strongest counterevidence (Huang; Stechly; Valmeekam) conceded: gains largely need a
  sound external check; (3) why the narrowed wording survives (MidiGenesis feedback comes from deterministic checks);
  (4) no music study.
