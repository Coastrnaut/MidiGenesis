# Research: Evidence C15-R3 (RP-096)

No NEEDS CLARIFICATION remained after clarify. Decisions:

## D1 Candidate roles
- **Decision**: Both candidates go to `links`, indirect.
- **Rationale**: Richards defines phrase-level theme classes by the operation at the start of the second half
  (repetition, variation, return, contrast) and counts them over 482 themes, so phrase-level repetition structure is
  countable in real repertoire. Van Balen et al. find, over 7,762 annotated Billboard sections, that chorus-like
  sections have measurable acoustic correlates while repetition-based detectors classify choruses better, so
  section-level structure is measurable and repetition is its stronger cue.
- **Alternatives**: Van Balen as contrary (rejected: its comparison supports repetition as the key section-level
  property; its weaker acoustic result limits only the acoustic features).

## D2 Directness
- **Decision**: Indirect for both (scout labels). Richards: analyst labels, no computed similarity, no generation;
  van Balen: audio features, not symbolic input.

## D3 Identity route
- **Decision**: Crossref for the MTO DOI; DataCite (`https://api.datacite.org/dois/10.5281/zenodo.1415623`) or
  OpenAlex by DOI for the ISMIR 2013 paper (title, authors, year, proceedings pages 107-112).

## D4 Full-text check
- **Decision**: Recompute both hashes (pre-check: match) and read Richards paras [7]-[8] and [60]-[61], Examples 37-38;
  van Balen Sec 2.3, Sec 3, Table 1, Sec 4-5 (check F = 0.52 vs 0.36 and the 7,762 count).

## D5 Argument note and reason wording
- **Decision**: Keep the note's entailment on counted links (Dai and MeloForm measure repetition structure; the Jazz
  Transformer study shows one unconstrained generator falling short) and the concession (structure tokens did not
  raise long-range repetition). Add merged items only as "(pending re-review)" if it fits in 4 sentences. Narrow
  `revised_text` to the generator family the round-2 review found, with a dated `wording_log` entry (lead decision
  2026-12-03, Phase B).
- **Alternatives**: Leave `revised_text` unchanged and report it (Phase A default; superseded by the lead decision).

## D6 Cross-reason duplicate
- **Decision**: Richards is also proposed for C15-R2 (RP-095); per-reason duplicate check only.
