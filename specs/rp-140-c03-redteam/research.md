# Phase 0 research decisions: RP-140

- **Decision**: OpenAlex `/works?search=` with `per-page=15`, select id, doi, title, publication_year, primary
  location, open_access, abstract_inverted_index. **Rationale**: primary index approved for the research lead; covers
  arXiv. **Alternatives**: Semantic Scholar (blocked), Google Scholar (bot-checked, not allowed).
- **Decision**: Crossref `/works?query=&rows=15` for the queries marked (X). **Rationale**: identity cross-check and a
  second index for the base rate. **Alternatives**: DataCite (used only for DataCite DOIs during verification).
- **Decision**: Screening on title + reconstructed abstract, stance relative to the reason. **Rationale**: brief
  requires top-15 screening with stance; abstracts make stance assignable. **Alternatives**: title only (too lossy).
- **Decision**: Verification reads the full OA PDF text around the locator (page/section/table). **Rationale**: brief
  requires reading the locator personally. **Alternatives**: abstract-only (rejected for included evidence).
- **Decision**: Directness convention: music reasons R1-R3 direct when measured on symbolic music / music generation;
  R4 direct when measured on generative models or LLM applications (music_domain flagged separately).
- **Decision**: The Phase 2 audit happens only after the blind corpus and opposing arguments are drafted in the
  scratchpad (timestamped), so the blind case cannot be shaped by C03's links.
