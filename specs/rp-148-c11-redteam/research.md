# Research decisions: RP-148

- **Decision**: OpenAlex `/works?search=` with `per-page=10`, pages 1 and 2 (20 hits), default relevance sort; Crossref `/works?query=&rows=15` for the (X) queries. **Rationale**: brief-allowed sources and the lead's per-page cap of 10; two pages give >= 15 screened. **Alternatives**: Semantic Scholar (blocked), Google Scholar (bot-check).
- **Decision**: screening stance assigned from title+abstract by the agent, against the original reason text (spec Clarifications). **Rationale**: transparent and re-checkable. **Alternatives**: keyword auto-coding (too noisy).
- **Decision**: verification reads OA PDFs via text extraction (pypdf if available, else the Read tool on PDF pages). **Rationale**: the locator must be read by the agent.
- **Decision**: identity = OpenAlex id + Crossref DOI (or DataCite DOI 10.48550/arXiv.* for preprints).
- **Decision**: directness per paper convention (provider/evaluation mechanism tested on LLMs served via APIs or local runtimes = direct; general software, cloud or ML-systems measurements = indirect; music_domain only for music generation).
- **Decision**: base rate counted per reason (and "claim") over unique screened works; irrelevant counted in `screened` only.
- **Decision**: well-known candidate works found by search but beyond the top 20 may be added by targeted title lookup; such lookups are logged as source `openalex-title` with reason and screened=1.
