# Verification: C20-R4 candidates (RP-117)

Date 2026-12-03. Identity by Crossref plus OpenAlex (looked up before the OpenAlex quota ran out). Hashes recomputed on
`docs/pdf/`. Locators read in pdftotext output.

| Candidate | Identity | sha256 | Copy | Locator read | Eligibility | Directness (scout → final) | music_domain |
|---|---|---|---|---|---|---|---|
| Six et al., TISMIR 2018 (doi:10.5334/tismir.4) | Crossref + OpenAlex W2891814689 | equal | published (journal proof PDF) | Sec. 1 pp. 56-57; Sec. 3.1; Sec. 5 pp. 64-65, fn. 7 (fixed seed) | tested (replication) | direct → direct | true |
| Urbano et al., JIIS 2013 (doi:10.1007/s10844-013-0249-4) | Crossref + OpenAlex W1988273857 | equal | author copy (UPF repository) | Sec. 7 author copy pp. 14-15; Sec. 8 pp. 16-17 (software standardization, trec_eval vs ntcireval) | reasoned analysis (names practices and consequences; one observed fact from code inspection) | indirect → indirect | true |
| Hentschel et al., Sci Data 2025 (doi:10.1038/s41597-025-04976-z) | Crossref + OpenAlex W4409781970 | equal | published (OA) | Background and Summary pp. 2-3; Methods p. 4; Technical Validation p. 8 | design description | direct → indirect (relabel: no test) | true |
| Boutard and Guastavino, CMJ 2012 (doi:10.1162/comj_a_00147) | Crossref + OpenAlex W1987466178 | equal | repository copy (McGill), journal pagination | Abstract p. 59; Discussion p. 74; Conclusion pp. 74-75 | observed case (what a posteriori documentation missed) | indirect → indirect | true |

No candidate was dropped as opinion-only. All four were merged as links. None was already in C20-R4.

Only Six et al. ("tested") carries directness "direct" (SC-004).

## Baseline note for the lead

The matrix shows 3 counted C20-R4 links (Pineau, Raji, Raff), with Simmhan partial. The ledger baseline for RP-117
still says 2, so it is stale. This feature uses 3, per the lead's decision of 2026-12-03.

## Red team RP-157 merges (2026-12-03)

| Work | Identity | sha256 equal | Locator read | Placement |
|---|---|---|---|---|
| doi:10.1038/s42256-024-00857-z | OpenAlex W4399893156 + Crossref | yes (e7a5f40a...) | Results, Fig. 2a | contrary, direct |
| doi:10.1016/j.patter.2023.100804 | OpenAlex W4385576721 + Crossref | yes (c433bced...) | Abstract; Sec 1 | contrary, direct, mixed |
| doi:10.1145/3589806.3600042 | Crossref (OpenAlex budget exhausted) | yes (5203c51e...) | Abstract; Sec 2 | contrary, indirect, weak |

## Round-3 re-review fixes (2026-12-03)

| Work | Check | Change |
|---|---|---|
| doi:10.1609/aaai.v32i1.11503 (Gundersen and Kjensmo 2018) | OJS PDF downloaded; sha256 e846152c... equals docs/pdf/gundersen2018.pdf | links -> contrary; source_url, cache_source_url, cache_file |
| doi:10.1145/3589806.3600042 (Raff and Farris 2023) | - | dropped; screening exclude |
| doi:10.1016/j.patter.2023.100804 (Kapoor and Narayanan) | arxiv-2207.07048.pdf text: 'caught by reading' sentences in abstract and Sec 4 civil-war study | finding/bearing scoped |
| doi:10.1007/s10844-013-0249-4 (Urbano) | pdftotext page 19 contains trec_eval/ntcireval | locator p. 19 |
| doi:10.1038/s42256-024-00857-z (Liang) | Crossref per review | venue 6(7):744-753 |
