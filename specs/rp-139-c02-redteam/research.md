# Research decisions: RP-139

- **Decision**: OpenAlex `/works?search=` with `per-page=25`, first 15 results screened per query.
  **Rationale**: the brief names OpenAlex (covers arXiv) and a 15-hit screen; relevance ordering is OpenAlex default.
  **Alternatives**: Crossref query.bibliographic as a second stream (rejected: doubles screening without a defined top-15 rule; Crossref kept for DOI identity).
- **Decision**: Stance judged from title + abstract (OpenAlex inverted index reconstructed) at screening; full text read only for included works.
  **Rationale**: feasible for ~555 rows; full-text reading reserved for evidence.
- **Decision**: Work key = first-author surname + year + first title word (lowercase, ascii), deduplicated by OpenAlex id.
- **Decision**: PDF download from arxiv.org/pdf/ID or the OpenAlex `best_oa_location.pdf_url`; saved to docs/pdf/<id>.pdf only if new; sha256 from the saved file; text extraction with pypdf (or pdftotext) in scratch.
- **Decision**: Directness per paper convention (R1-R3 music generation; R4 LLM agents/applications).
- **Decision**: Base rate per reason = counts of screened rows by stance (irrelevant included in screened total).
- **Decision**: Phase 2 audit inputs: lit/C02.json (full), lit/review-round2-*.json, lit/review-round3-C02.json if present, argument-nodes/C02.md, the C02 section of counterarguments.md.
