# Research decisions: RP-156

## D1 Search source while OpenAlex is out of budget
- Decision: Crossref works `query` (rows 20) + DataCite DOIs restricted to `client-id=arxiv.content` (page size 15) per
  query; source recorded in every log line with a note that the OpenAlex daily budget is exhausted on 2026-12-03
  (HTTP 429, reported by the lead; not probed repeatedly). Europe PMC not used for the preregistered set.
- Deviation: the acceptance text names OpenAlex and arXiv-via-OpenAlex; this run substitutes Crossref and DataCite
  (which indexes arXiv DOIs 10.48550/arXiv.*). Hit counts are therefore not comparable with OpenAlex-based logs.
- Alternatives: wait for the OpenAlex reset (blocks the run); add funds (forbidden); call OpenAlex without the key
  (forbidden); Semantic Scholar (blocked); arXiv API (not allowed).

## D2 Screening procedure
- Decision: deterministic first pass marks hits with no topical terms (provenance, licence, dataset, similarity,
  plagiarism, copyright, memorization, music, novelty, creativity, aesthetic ...) as `irrelevant/exclude: off-topic`;
  every remaining hit is judged by hand from title/abstract for stance and decision.
- Rationale: 35 hits x 36 queries is too many to read in full; off-topic titles are unambiguous.

## D3 Verification
- Decision: identity from the Crossref or DataCite record (DOI) plus arXiv id where present; OpenAlex ID lookup only
  if it answers with the key header; PDF from arxiv.org/pdf/ID or the publisher's open archive; sha256 by hashlib;
  locator (section/table/page) read in extracted text.

## D4 Directness convention
- Decision: per clarify session: R2/R4 direct only on symbolic music or music generation; R1/R3 direct when tested on
  ML/LLM pipelines, datasets or applications.

## D5 Supplementary lookups
- Decision: well-known works the red team knows of but the preregistered queries miss may be looked up by title,
  logged with `"supplementary": "post hoc, not preregistered"`, and counted separately from the base rate.

## D6 Run record (2026-12-03, implement)
- 72 preregistered calls logged (36 queries x Crossref + DataCite-arXiv). Crossref returned 20 records for every
  query; DataCite-arXiv returned 0-15 (most queries 0, because DataCite `query` ANDs the terms), so the 15+ screened
  per query come from Crossref. Recorded per call in `search-log-redteam-C19.jsonl` with the deviation note.
- 12 post hoc lookups (Crossref `query.bibliographic` or DataCite title search) for known works the preregistered
  queries missed, each flagged `"supplementary": "post hoc, not preregistered"`; 4 resulting includes (Basu 2021,
  Yuan 2023, Longpre 2024, Liang 2024) are counted in the CSV and reported as `of_which_supplementary_post_hoc`.
- OpenAlex: works search not used (budget exhausted); keyed ID lookups by DOI (bearer header, key never logged)
  answered 200 and were used for identity of all 13 included works.
- One PsyArXiv accepted manuscript (Pichot et al.) was served as .docx; text was extracted from the XML (no code run
  from it) and cached as docs/pdf/psyarxiv-wtd8n.docx with sha256.
- Checklist gate: requirements.md 16/16; review.md 0/19 (reviewer-owned, unticked by design); per the brief the run
  continued without stopping.
