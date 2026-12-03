# Research decisions: RP-154

## D1 Search source while OpenAlex is out of budget
- Decision: Crossref works `query` (rows 20) + DataCite DOIs restricted to `client-id=arxiv.content` (page size 15) per
  query; source recorded in every log line with a note that OpenAlex answered 429 `daily_budget`.
- Rationale: brief permits Crossref/DataCite; DataCite indexes arXiv DOIs (10.48550/arXiv.*), which covers ML/music
  preprints that Crossref misses.
- Alternatives: wait for the OpenAlex reset (blocks the run for ~8 h); add funds (forbidden); Semantic Scholar
  (blocked); arXiv API (not allowed).

## D2 Screening procedure
- Decision: deterministic first pass flags off-topic hits by title/abstract (no music/generation/structure/planning
  terms) as `irrelevant/exclude: off-topic`; every remaining hit is judged by hand for stance and decision.
- Rationale: 35 hits x 36 queries is too many to read in full; titles of off-topic hits (e.g. chemistry, medicine) are
  unambiguous. Manual judgement stays on every candidate that could bear on the reason.
- Alternatives: manual judgement for all rows (no added validity for clearly off-topic rows).

## D3 Verification
- Decision: identity from the Crossref or DataCite record (DOI) plus arXiv id where present; PDF from arxiv.org/pdf/ID
  or the publisher's open archive; sha256 by hashlib; locator (section/table/page) read in extracted text.
- Rationale: brief FR-005.

## D4 Directness convention
- Decision: per clarify session: direct only when measured on symbolic music or music generation; text planning
  studies are indirect (music_domain=false).
