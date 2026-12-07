# RP-176 fixes for C12

Source audit: docs/lab/paper/archive/reread-audit/reread-C12.json (29 links, 0 major, 9 minor links, 13 defects, 0 counted changes).
Record: docs/lab/paper/evidence/literature/C12.json. The current record equalled the pin (541a5aa6) for every field touched, so every
record fix is "applied". Page and wording fixes were checked against the cached PDFs (pdftotext): FrugalGPT Table 1 on
p. 7; Kapoor et al. Sec 2.3 on p. 3, Fig. 1 on p. 4; arXiv:2609.28585 byline "Jinqian Zhang ... Bibo Tu", Sec 7.1 on
p. 10, "17 of 95" on p. 13; HPCA paper Sec III Methodology, Sec IV/V figures on pp. 5, 6, 9; Ahia et al. "5 times" on
p. 3, Fig. 2 on p. 4; arXiv:2603.00356 "the heterogeneous cost of inference requests" (Abstract), CAIS '26 San Jose,
Sec 5.2 from p. 5, 47% spot throttle rate in Sec 6 Discussion on p. 8; arXiv:2609.29095 Fig. 1 on p. 4, Table 12 on
p. 21; arXiv:2609.38699 NeurIPS 2026 6th Workshop on Mathematical Reasoning and AI footer on p. 1.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C12-R1 | arxiv:2305.05176 | locator | applied | audit defect 1; Table 1 moved to p. 7 |
| 2 | C12-R1 | arxiv:2407.01502 | locator | applied | audit defect 1; Sec 2.2 -> Sec 2.3 |
| 3 | C12-R1 | arxiv:2407.01502 | manuscript (line 957) | declined | audit defect 2; manuscript field, not editable under this brief; copied to "Manuscript fixes for the lead" |
| 4 | C12-R1 | arxiv:2609.28585 | identity (authors) | applied | audit defect 1; byline romanisation Jinqian Zhang, Bibo Tu |
| 5 | C12-R1 | arxiv:2609.28585 | locator | applied | audit defect 2; Sec 7.1 p. 10, repository audit p. 13 |
| 6 | C12-R1 | doi:10.1109/hpca68181.2026.11408569 | locator | applied | audit defect 1; section numerals shifted to IV-A, IV-B, V-A with pages |
| 7 | C12-R1 | doi:10.18653/v1/2023.emnlp-main.614 | locator | applied | audit defect 1; Sec 2.2 RQ1 (p. 3) |
| 8 | C12-R2 | arxiv:2603.00356 | identity (venue) | applied | audit defect 1; CAIS '26 per the arXiv v1 ACM reference format, arXiv v1 read |
| 9 | C12-R2 | arxiv:2603.00356 | locator | applied | audit defect 2; Sec 5.2 pp. 5-6, Sec 6 Discussion p. 8 |
| 10 | C12-R2 | arxiv:2603.00356 | limitations | applied | audit defect 3; non-verbatim quoted phrase replaced by the source's wording (unquoted paraphrase) |
| 11 | C12-R3 | doi:10.1145/2080.357392 | manuscript (line 958) | declined | audit defect 1; manuscript field, not editable under this brief; copied to "Manuscript fixes for the lead" |
| 12 | C12-R3 | arxiv:2609.29095 | locator | applied | audit defect 1; Fig. 1 p. 4, Table 12 p. 21 |
| 13 | C12-R4 | arxiv:2609.38699 | identity (venue) | applied | audit defect 1; NeurIPS 2026 workshop per arXiv v1 footer |

music_domain (brief rule 5, no audit defect): 17 links had no music_domain key; all set to `false` (none studies
music; matches the audit's "record value null, read as false" notes, and for the two links outside the audit sample,
arxiv:2511.17006 tool-use agents and aaai:AAAI88-009 time-dependent planning, by the same rule). One wording_log entry
per link: C12-R1 arxiv:2305.05176, arxiv:2407.01502, doi:10.18653/v1/2025.findings-acl.1274, arxiv:2503.04697,
arxiv:2511.17006; C12-R2 arxiv:2401.00588, openalex:W2111087562, arxiv:2411.15997; C12-R3 doi:10.1145/2080.357392,
doi:10.1145/568522.568525, doi:10.1145/2429069.2429100, arxiv:2611.23307; C12-R4 doi:10.1609/aimag.v17i3.1232,
aaai:AAAI88-009, doi:10.52202/085713-4082, doi:10.52202/085713-0793, arxiv:2308.03688. The other 17 links already
held `false`.

wording_log: 28 entries appended (11 record fixes, 17 music_domain); existing entries unchanged.

## Needs round-14 review

None (the audit counts 0 changes_counted defects and no uncount_via_review fixes).

## Manuscript fixes for the lead

- line 957: current 'LLM call costs are not reliably bounded by the model itself, so the caller must cap spend before dispatch (Kapoor et al. 2025).' -> fix 'LLM agent costs can differ by almost two orders of magnitude at similar accuracy and are rarely reported (Kapoor et al. 2025), so the caller must account for and cap spend before dispatch.' (arxiv:2407.01502; audit defect 2)
- line 958: current 'After an uncertain failure the caller cannot know whether a remote call executed, so refusing automatic resend avoids silent duplicate execution (Birrell and Nelson 1984).' -> fix 'After an uncertain failure the caller cannot know whether a remote call executed (Birrell and Nelson 1984), so refusing automatic resend avoids silent duplicate execution.' (doi:10.1145/2080.357392; audit defect 1)

Not carried over: three manuscript[] verdicts `false_match` (lines 827 ChatDev, 838 Tam et al., 852 Zhang et al.) are
name collisions in the audit's citation matcher with an empty fix, not defects of the manuscript.
