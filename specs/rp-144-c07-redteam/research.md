# Research decisions: RP-144

- **Decision**: OpenAlex `/works?search=` with `per-page=10`, pages 1 and 2 (20 hits screened, >= 15 required), default
  relevance sort; Crossref `/works?query=&rows=15` for the (X) queries. **Rationale**: brief-allowed sources; OpenAlex
  indexes arXiv; brief caps per-page at 10. **Alternatives**: Semantic Scholar (blocked), Google Scholar (bot-check).
- **Decision**: screening stance assigned from title + abstract (OpenAlex inverted index) relative to the reason's
  negation. **Rationale**: transparent and re-checkable. **Alternatives**: keyword auto-coding (too noisy).
- **Decision**: verification reads OA PDFs via text extraction (pypdf if available) and agent reading of the located
  passage. **Rationale**: the locator must be read. **Alternatives**: abstracts only (insufficient per brief).
- **Decision**: identity = OpenAlex id + Crossref DOI (or DataCite DOI 10.48550/arXiv.* for preprints).
- **Decision**: directness per clarification 5 (same mechanism in real applications or LLM agents = direct).
- **Decision**: base rate counted per reason over unique screened works; irrelevant counted in `screened` only.
