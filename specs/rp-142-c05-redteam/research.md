# Research decisions: RP-142

- **Decision**: OpenAlex `/works?search=` with `per-page=15`, default relevance sort; Crossref `/works?query=&rows=15` for
  the (X) queries. **Rationale**: brief-allowed sources; OpenAlex indexes arXiv. **Alternatives**: Semantic Scholar
  (blocked), Google Scholar (bot-check).
- **Decision**: screening stance assigned from title plus abstract (OpenAlex abstract inverted index) by the agent,
  relative to the reason's negation. **Rationale**: transparent and re-checkable. **Alternatives**: keyword auto-coding
  (too noisy).
- **Decision**: verification reads OA PDFs via text extraction (pypdf if installed, else the Read tool on pages).
  **Rationale**: the locator must be read by the agent. **Alternatives**: abstracts only (insufficient per brief).
- **Decision**: identity = OpenAlex id + Crossref DOI, or the DataCite DOI 10.48550/arXiv.* for preprints.
- **Decision**: directness per paper convention (tool/agent/validation mechanism tested in LLM agents = direct; music
  claims need symbolic music or music generation).
- **Decision**: base rate counted per reason over unique screened works; irrelevant counted in `screened` only.
- **Decision**: Phase 2 reads `git show HEAD:docs/lab/paper/evidence/literature/C05.json` and the working copy, because a concurrent
  agent is editing it; findings name which version they refer to.
