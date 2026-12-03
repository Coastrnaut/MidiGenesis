# Research decisions: RP-141

- **Decision**: OpenAlex `/works?search=` with `per-page=15`, default relevance sort; Crossref `/works?query=&rows=15` for the
  (X) queries. **Rationale**: brief-allowed sources; OpenAlex indexes arXiv. **Alternatives**: Semantic Scholar (blocked), Google Scholar (bot-check).
- **Decision**: screening stance assigned from title+abstract (OpenAlex abstract inverted index) by the agent, relative to the
  reason's negation. **Rationale**: transparent, reproducible by re-reading the abstract. **Alternatives**: keyword auto-coding (too noisy).
- **Decision**: verification reads arXiv/OA PDFs via text extraction (pypdf if available, else manual Read of pages).
  **Rationale**: locator must be read by the agent. **Alternatives**: abstracts only (insufficient per brief).
- **Decision**: identity = OpenAlex id + Crossref DOI (or DataCite DOI 10.48550/arXiv.* for preprints).
- **Decision**: directness per paper convention (agent mechanism in LLM agents = direct; music claims need symbolic music).
- **Decision**: base rate counted per reason over unique screened works; irrelevant counted in `screened` only.
