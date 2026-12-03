# Research decisions: RP-146

- **Decision**: OpenAlex `/works?search=` with `per-page=10`, pages 1 and 2 (20 hits, >=15 screened), default relevance sort;
  Crossref `/works?query=&rows=15` for 3 queries per reason. **Rationale**: brief-allowed sources; OpenAlex indexes arXiv;
  per-page cap of 10 set by the lead. **Alternatives**: Semantic Scholar (blocked), Google Scholar (bot-check).
- **Decision**: screening stance assigned from title + abstract (OpenAlex inverted index) by the agent relative to the
  original reason text. **Rationale**: transparent, re-checkable. **Alternatives**: keyword auto-coding (too noisy).
- **Decision**: verification reads OA PDFs via text extraction (pypdf if available, else pdftotext, else Read of pages).
- **Decision**: identity = OpenAlex id + Crossref DOI (or DataCite DOI 10.48550/arXiv.* for preprints).
- **Decision**: directness for C09 (systems claim): direct = mechanism measured on real storage, versioning, branching or
  archive systems; music_domain true only when measured on music software or works. Note in the audit where a link is
  "direct" for storage but indirect for music workspaces.
- **Decision**: base rate counted per reason over unique screened works; irrelevant counted in `screened` only.
