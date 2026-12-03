# Verification: C20-R3 (RP-116)

Date 2026-12-03.

## Scout candidate

| Candidate | Identity | sha256 | Locator read | Placement |
|---|---|---|---|---|
| Sturm, GTZAN (arXiv 1306.1461) | DataCite 10.48550/arXiv.1306.1461 matches (title, author, 2013) | equal to cache_sha256 | Sec. 1 (two claims disproved); Sec. 4.2 pp. 18-19: drops of 7 (MD) to 25 (MAPsCAT) points between ST and AF; the significance ordering changes; Fig. 5 | links, direct, music; preprint |

The finding was corrected to match the text. The 7-25 point decreases are in normalized accuracy between the standard and
artist-filtered partitions, and the significance ordering changes.

Published version: the Crossref title search found none. The OpenAlex published-version search could not run because
the OpenAlex daily quota was exhausted on 2026-12-03 (HTTP 429, retry after about 8 h). The entry is keyed by its arXiv id.

## Contrary search (US2)

There were 7 contrary queries over 2 sources (Crossref and Europe PMC), each logged with notes "RP-116: contrary search".
OpenAlex was unavailable (quota). DBLP showed a bot challenge and was not used.

| Work | Identity | Full text (cache) | Decision |
|---|---|---|---|
| Serra-Garcia and Gneezy 2021, Sci Adv (doi:10.1126/sciadv.abd1705) | Crossref + Europe PMC PMC8139580 | epmc-PMC8139580.xml (CC BY-NC) | contrary, indirect, not music |
| von Hippel 2022, Perspect Psychol Sci (doi:10.1177/17456916211072525) | Crossref + Europe PMC PMC10460510 | pmc-PMC10460510.html (PMC author manuscript) | contrary, indirect, not music |
| Clark, Connor and Isch 2023, PNAS (doi:10.1073/pnas.2304862120) | Crossref + Europe PMC PMC10629524 | epmc-PMC10629524.xml (CC BY) | link (qualifies the speed of self-correction), indirect, not music |
| Two retraction-citation papers (doi:10.1016/j.ijnurstu.2018.10.003; doi:10.1007/s11192-024-05147-4) | title and abstract only | - | excluded: retractions, not negative findings (context) |

The new full texts are cached in `docs/pdf/` (gitignored), and their sha256 values are recorded in each entry.

Classification (research.md D4): evidence that refuted findings kept being cited as if they were valid counts as contrary.
Publication-bias frequency is context only; the note keeps the earlier concession about it.

## Result

The sentence "No contrary study was found" is removed. The note now reports the search and concedes that negative
findings delimit slowly in practice.

## T017 and red team RP-157 (2026-12-03)

| Work | Identity | sha256 equal | Locator read | Placement |
|---|---|---|---|---|
| arxiv:1306.1461 (T017) | OpenAlex W3102568015 + DataCite | yes (unchanged) | unchanged | link (music), no published version found (Crossref) |
| doi:10.48550/arxiv.2305.04587 | OpenAlex W4388912610 + DataCite | yes (75ae8f3f...) | pp. 2, 5, 7 | contrary, indirect |
| doi:10.48550/arxiv.1709.06560 | as RP-115 | yes (0fc34bc1...) | Random seeds section | contrary, direct |
| doi:10.48550/arxiv.2103.03098 | as RP-115 | yes (1f458f7e...) | Abstract; Sec 2.1 | contrary, direct |

## Round-3 re-review fixes (2026-12-03)

No new works. Changes: Clark et al. 2023 count_status not counted; Bouthillier R3 note; note markers. Reviewer's
locator and sha256 checks (Sturm ce8c32d8..., Clark a3a0dfce..., Pawel 75ae8f3f...) relied on; no record changed.
