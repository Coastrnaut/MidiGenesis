# Research: Evidence C01-R1 (RP-038)

No NEEDS CLARIFICATION remained after clarify. Decisions:

## D1 Candidate role
- **Decision**: NotaGen (doi:10.24963/ijcai.2025/1134; arXiv 2502.18008) goes to `contrary`, not `links`.
- **Rationale**: Its finding (93.0% period / 94.6% instrumentation label accuracy from an end-to-end ABC model with no
  attribute layer) limits the reason; it does not show that explicit attributes are followed better.
- **Alternatives**: Count as supporting (rejected: fails the "because" test); ignore (rejected: FR-014 of the
  umbrella requires contrary results to be reported).

## D2 Identity route
- **Decision**: Crossref `works/10.24963/ijcai.2025/1134` for title, authors, year, venue; OpenAlex by DOI or
  `ids.arxiv` for the OpenAlex ID (the candidate's field is empty).
- **Rationale**: IJCAI DOIs are Crossref-registered; OpenAlex fills the missing ID.
- **Alternatives**: arXiv API (not allowed by the brief).

## D3 Full-text check
- **Decision**: Recompute sha256 of `docs/pdf/arxiv-2502.18008.pdf` (present), compare with
  `b10f17fd...6bf1431`; read Sec 4.2/Table 2 and Sec 4.3/Fig 4 from extracted text.
- **Rationale**: The brief requires the implementer to read the locator; the cached arXiv version is the read version.
- **Alternatives**: Download the IJCAI PDF (only if hash mismatch or locator unreadable).

## D4 Argument note
- **Decision**: Keep the three counted links as the entailment; strongest counterevidence becomes the end-to-end
  models (Text2midi, NotaGen) reaching attribute adherence without an explicit layer; answer by scope (general-purpose
  LLMs, fine-grained checkable attributes), concede the single small comparison (MuseCoco, 21 prompts).
- **Alternatives**: Name only Text2midi (rejected: NotaGen is the stronger, newer, peer-reviewed result).

## D5 Duplicate check
- **Decision**: Compare work_key, DOI and arXiv ID against all C01-R1 links and contrary items before merging.
