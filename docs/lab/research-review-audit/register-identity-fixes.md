# Source-register identity fixes (2026-12-09)

Follow-up to [continuity-oracle-proposal.md](continuity-oracle-proposal.md) section 10, which found two sources.json
records that differ from their current API records. Each was checked against its own registry record on 2026-12-09
(arXiv API and abstract pages, OpenReview, DataCite, doi.org RA lookup, OpenAlex, Crossref). Only the hand-edited claim
JSONs were changed; sources.json, sources.csv, SOURCES.md and the other integrate outputs were regenerated with
`python -I tools/integrate.py` and `python -I tools/build_sources.py --offline` (0 network requests).

## 1. FIGARO (work_key arxiv:2201.10936)

Evidence:

| Record | Title | Date |
|---|---|---|
| arXiv API and abs page, v1, v2, v3, v4 (each queried by version) | FIGARO: Generating Symbolic Music with Fine-Grained Artistic Control | v1 2022-01-26, v2 2022-02-01, v3 2022-03-01, v4 2024-02-22 (comment "Published in ICLR 2023") |
| OpenAlex W4221148975 (doi 10.48550/arxiv.2201.10936) | same as arXiv | 2023 |
| OpenReview ICLR 2023 forum NyR8OZFHw6i (venue record) | FIGARO: Controllable Music Generation using Learned and Expert Features | ICLR 2023 |
| Cached PDF figaro-2201.10936v4.pdf (sha256 6ca3f144..., the copy read), page 1 | FIGARO: Controllable Music Generation using Expert and Learned Features ("Published as a conference paper at ICLR 2023") | 2024-02-22 |

Decision: the proposal's reading is the wrong way round. The stored title is not an older version's title; it is the
title of the published ICLR 2023 venue record (OpenReview), set by RP-180 on 2026-12-05. The arXiv metadata never
changed title across its four versions, so arXiv and OpenAlex still carry the v1 preprint title. Identity: arXiv
2201.10936 = the ICLR 2023 paper; title of record stays the venue title; edition read is arXiv v4, the camera-ready
PDF, whose printed title swaps "Learned" and "Expert". No title or key change.

| File | Field | Old | New |
|---|---|---|---|
| evidence/literature/C01.json, reasons[id=C01-R1].links[work_key=arxiv:2201.10936] | version | published | published (ICLR 2023; OpenReview forum NyR8OZFHw6i, venue title ...). Edition read: arXiv 2201.10936v4 (22 Feb 2024), the ICLR camera-ready PDF ... printed title has the words swapped ... arXiv metadata of all four versions and OpenAlex W4221148975 keep the v1 preprint title ... |
| evidence/literature/C16.json, reasons[id=C16-R1].links[work_key=arxiv:2201.10936] | version | published (arXiv v4 read; PDF header 'Published as a conference paper at ICLR 2023'; arXiv metadata carries an earlier title) | the same edition note as C01 |
| evidence/literature/C16.json, same link | openalex | (empty) | W4221148975 (matches C01) |

## 2. Composer's Assistant (work_key doi:10.5281/zenodo.10265291)

Evidence:

| Record | Result |
|---|---|
| DataCite 10.5281/zenodo.10265290 | ConferencePaper, ISMIR, 2023-11-04, Malandro; relatedIdentifier HasVersion 10.5281/zenodo.10265291: the concept DOI |
| DataCite 10.5281/zenodo.10265291 | same metadata; IsVersionOf 10.5281/zenodo.10265290: the version DOI (Zenodo record 10265291, which holds the proceedings PDF 000038.pdf) |
| doi.org RA lookup, both DOIs | DataCite |
| Crossref /works, both DOIs | 404 (not Crossref-registered) |
| OpenAlex doi:...290 and doi:...291 | both return W6930077522, keyed by the concept DOI ...290 |
| OpenAlex W4318752072 | the arXiv preprint 2301.12525 (a separate work) |
| Cached PDF arxiv-2301.12525.pdf (sha256 aaeef272..., the copy read) | header arXiv:2301.12525v2, 14 Jul 2023 |

Decision: the stored DOI is correct. 10.5281/zenodo.10265291 is the version DOI of the single ISMIR 2023 proceedings
version and names that exact edition; ...290 is the concept DOI that OpenAlex indexes. The OpenAlex redirect and the
missing Crossref record are registry properties, not an identity error. The work_key and doi stay. The openalex field
stays W4318752072 (the arXiv work, the edition read); switching it to W6930077522 would, in an offline rebuild, drop the
licence and OA status that come from the cached W4318752072 record. The edition read is now stated in the record.

| File | Field | Old | New |
|---|---|---|---|
| evidence/literature/C07.json, reasons[id=C07-R4].links[work_key=doi:10.5281/zenodo.10265291] | version | published | published (ISMIR 2023 proceedings; DataCite DOI 10.5281/zenodo.10265291 is the version DOI of Zenodo record 10265291, issued 2023-11-04, IsVersionOf the concept DOI 10.5281/zenodo.10265290; OpenAlex W6930077522 indexes the concept DOI and resolves both to it; Crossref has no record because the DOI is DataCite-registered). Edition read: arXiv 2301.12525v2 (14 Jul 2023), OpenAlex W4318752072; the Zenodo proceedings PDF was not read. |
| evidence/literature/C01.json, displaced_reasons[former_id=C01-R4].links[work_key=doi:10.5281/zenodo.10265291] | version | published | the same edition note |

Each change has a dated wording_log entry in its claim JSON (C01 +2, C07 +1, C16 +2).

## Regenerated outputs

- sources.json / sources.csv / SOURCES.md: FIGARO and Composer's Assistant carry the edition notes in `version`;
  Composer's Assistant's pdf_url is now pinned to https://arxiv.org/pdf/2301.12525v2 (the build reads the "v2" from the
  edition note; it matches the cached file's header). Method stays `arxiv`.
- evidence-register.json: the two `version` fields.
- counterarguments.md and redteam-register.json/.md: wording_log counts C01 107 -> 109, C07 95 -> 96, C16 89 -> 91.

Counts (integrate validation report and sources.json summary), before and after: 392 counted links, 317 works with a
counted link, 196 indirect counted links; also unchanged: 707 works, 495 links, 374 counted links with a PDF URL, 647
with a PDF URL, 360 with a licence.

## Left as is

- sources.json's resolution cache still holds `doi:10.5281/zenodo.10265291` as not found in OpenAlex (queried before
  OpenAlex indexed the Zenodo record). It is generated; a later non-offline `--refresh` run would resolve it to
  W6930077522. No count depends on it.
- Historical review, red-team and candidate files that mention these works, the `verified.identity` notes of 2026-12-03
  (already correct: they name the concept DOI), and continuity-oracle-proposal.md section 10 (whose FIGARO wording this
  log corrects) were not edited.
