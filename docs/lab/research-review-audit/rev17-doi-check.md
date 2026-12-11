# REV-17 pre-step: DOI check (Okuda and Jo)

Checked 2026-12-09 against Crossref and DataCite. Generic User-Agent, no key, only the DOI in the URL.

## The DOI

doi:10.5281/zenodo.8329764. It was the one DOI left "not settled offline" in rev17-findings.csv row 48: the
manuscript cites 8329764, but the archived file is record 8329765 (docs/lab/pdf/zenodo-8329765-okuda-aimc2023.pdf).

## Crossref

- `api.crossref.org/works/10.5281/zenodo.8329764`: HTTP 404. Same for 8329765.
- `/works/<doi>/agency`: both DOIs are registered with DataCite, not Crossref.

## DataCite record fields

| Field | 10.5281/zenodo.8329764 | 10.5281/zenodo.8329765 |
|---|---|---|
| Title | Investigation of Live Coding Using a Combination of ChatGPT and Fine-Tuned GPT-3 | same |
| Creators | Okuda, Tomoki | Okuda, Tomoki |
| Year | 2023 | 2023 |
| Publisher | Zenodo | Zenodo |
| Type | ConferencePaper | ConferencePaper |
| Relations | HasVersion 8329765; IsPartOf ISBN 978-0-9957862-9-5; IsPartOf zenodo community aimc | IsVersionOf 8329764; same IsPartOf |

So 8329764 is the Zenodo concept DOI and 8329765 is the version that was read.

## Comparison with the paper

| Item | Paper | Registry | Result |
|---|---|---|---|
| DOI | manuscript.md:1377 doi:10.5281/zenodo.8329764, version noted as 8329765; sources.csv:649 10.5281/zenodo.8329764 | concept 8329764, version 8329765 | match |
| Title | same title (manuscript.md:1377, sources.csv:649) | same | match |
| Authors | manuscript.md:1377 Tomoki Okuda and Kazuhiro Jo; sources.csv:649 Tomoki Okuda | Okuda, Tomoki only | match for the first author. The PDF header (zenodo-8329765-okuda-aimc2023.txt lines 8-22) lists both Okuda and Jo, so the manuscript is right and the registry record is incomplete |
| Year | 2023 | 2023 | match |
| Venue | manuscript: Proceedings of the 4th Conference on AI Music Creativity (AIMC 2023); sources.csv: Zenodo | Zenodo, AIMC community, AIMC ISBN | match (the PDF prints "AIMC 2023"; the edition number is not in the registry record) |

## Fix

None needed. The fix from rev17-leftovers.md section (c) is already in the manuscript:

- docs/lab/paper/manuscript.md:1377 (old 1046, then 1050): "- Okuda and Jo (2023). ... doi:10.5281/zenodo.8329764."
  -> "- Tomoki Okuda and Kazuhiro Jo (2023). ... doi:10.5281/zenodo.8329764 (Zenodo concept DOI; the version read is
  doi:10.5281/zenodo.8329765)."

sources.csv:649 keeps the single author as given by OpenAlex and DataCite. That is a registry field, not a citation
error, and the row's used_in name is "Okuda and Jo". The row 48 item in rev17-findings.csv is settled: keep 8329764.
