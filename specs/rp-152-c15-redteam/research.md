# Research decisions: RP-152

- **Decision**: OpenAlex `/works?search=` with `per-page=10`, pages 1-2 (20 hits), first 15 screened per query.
  **Rationale**: the brief caps page size at 10 and asks for 15+ screened; relevance order is OpenAlex default.
  **Alternatives**: one page of 25 (rejected: per-page cap).
- **Decision**: If OpenAlex returns 429/402 or a budget error, rerun the same query on Crossref `query.bibliographic`
  (rows 10, two offsets), and on Europe PMC for R4 perception queries; log the source actually used.
  **Rationale**: owner forbids adding funds; the brief names these fallbacks.
- **Decision**: Stance judged from title + abstract at screening; full text read only for included works.
- **Decision**: Work key = first-author surname + year + first title word + OpenAlex id (or DOI suffix if Crossref only).
- **Decision**: PDFs from arxiv.org/pdf/ID, ISMIR/TISMIR archives or OpenAlex `best_oa_location.pdf_url`; saved to
  docs/pdf/ only if new; sha256 from the saved file; text extracted in scratch.
- **Decision**: Directness per paper convention: C15 is a music claim, direct = measured on symbolic music or music
  generation.
- **Decision**: Base rate per reason = counts of screened rows by stance (irrelevant included in screened total).
- **Decision**: Phase 2 audit inputs: lit/C15.json (HEAD via git show, and working copy, read-only),
  lit/review-round2-*.json, lit/review-round3-C15.json if present, argument-nodes/C15.md, the C15 section of
  counterarguments.md.
