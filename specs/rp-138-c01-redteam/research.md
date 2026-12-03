# Research decisions: RP-138

## D1 Search sources
- Decision: OpenAlex `/works?search=` for every preregistered query (per_page 15, relevance order); Crossref `/works?query=` cross-check for the first two queries of each reason; DataCite for arXiv DOIs during verification.
- Rationale: OpenAlex indexes arXiv and most venues; Crossref adds publisher-registered works; both are permitted.
- Alternatives: Semantic Scholar (blocked by owner rule); Google Scholar (bot checks, forbidden).

## D2 Screening basis
- Decision: title plus OpenAlex abstract (inverted index reconstructed) at screening; full text only for includes.
- Rationale: ~500 rows; full-text screening every hit is infeasible; includes get full verification.

## D3 Stance coding
- Decision: supports / opposes / mixed / irrelevant relative to the reason (original or revised text, see spec Clarifications); include only opposes/mixed works with open-access full text plus at most a few supports needed for the base-rate audit.
- Alternatives: coding against the claim only (loses per-reason resolution).

## D4 Directness
- Decision: paper's convention: R1, R4 and the music-validity part of R2 are direct only on symbolic music/music generation; R2 format-restriction and R3 LLM-variance mechanisms are direct when tested in LLM applications.

## D5 Verification
- Decision: identity from OpenAlex id plus Crossref DOI or DataCite arXiv DOI; PDF from arXiv `https://arxiv.org/pdf/ID` or the OpenAlex OA URL; sha256 recorded; text extracted locally (pypdf or pdftotext if available, else the PDF skill's tools) and the locator read; downloaded files are never executed.

## D6 Key handling
- Decision: key read with `tr -d '\r\n ' < openalex_key` into a header only inside curl; never echoed, never in URLs, logs or files.
