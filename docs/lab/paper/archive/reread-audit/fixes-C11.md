# RP-176 fixes for C11

Source: docs/lab/paper/archive/reread-audit/reread-C11.json (pin 541a5aa6). lit/C11.json was unchanged since the pin, so every
record fix was applied as written. Page numbers were re-checked against the cached PDFs in docs/lab/pdf
(pdftotext page breaks): HAL Fig. 2 p.7, Fig. 3 p.6, Fig. 4 p.8, author "Kangheng Liu" p.1; Model Equality Testing
Sec 5 starts p.8, Table 1 and R2 = 0.392 on p.9; Verma Sec 4.1 p.9, Table 2 p.10; Lessons from the Trenches v3 p.1
author order; FrugalGPT Table 3 (GPT-4 on HEADLINES and OVERRULING, GPT-3 on COQA).

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C11-R1 | arxiv:2211.09110 | entailment | applied | "precondition" replaced with "enable direct head-to-head comparison" |
| 2 | C11-R1 | arxiv:2405.14782 | identity (authors) | applied | v3 author order (Abbasi 4th, Forde 5th, Gao 6th) |
| 3 | C11-R1 | arxiv:2405.14782 | reference (manuscript line 761) | applied (lead) | manuscript field; copied below, not edited |
| 4 | C11-R1 | arxiv:2510.11977 | identity (venue) | applied | "; arXiv v1 (13 Oct 2025) read"; also expanded author "K. Liu" to "Kangheng Liu" (named in the audit problem, checked on p.1) |
| 5 | C11-R1 | arxiv:2510.11977 | locator | applied | Fig. 2 p.7, Fig. 3 p.6 |
| 6 | C11-R2 | doi:10.1162/99608f92.5317da47 | identity (venue) | applied | "; arXiv v3 (31 Oct 2023) read" |
| 7 | C11-R2 | arxiv:2410.20247 | locator | applied | Sec 5 pp. 8-9, footnote 7 p.8, Table 1 p.9 |
| 8 | C11-R2 | arxiv:2410.20247 | counterevidence | applied | Fig. 4 right p.8 -> p.9 |
| 9 | C11-R2 | arxiv:2610.33949 | locator | applied | Sec 4.1 p.9, Table 2 p.10 |
| 10 | C11-R3 | arxiv:2305.05176 | finding | applied | cascade matched the best individual LLM (GPT-4 on two datasets, GPT-3 on COQA) |
| 11 | C11-R3 | arxiv:2305.05176 | entailment | applied | "Only" removed |
| 12 | C11-R3 | arxiv:2407.01502 | manuscript (line 957) | applied (lead) | manuscript field; copied below, not edited |
| 13 | C11-R3 | arxiv:2404.14618 | identity (venue) | applied | "; arXiv v1 (22 Apr 2024) read" |
| 14 | C11-R4 | doi:10.1162/99608f92.5317da47 | identity (venue) | applied | "; arXiv v3 (31 Oct 2023) read" |
| 15 | C11-R4 | arxiv:2510.11977 | identity (venue) | applied | same as #4, incl. "Kangheng Liu" |
| 16 | C11-R4 | arxiv:2510.11977 | locator | applied | finding 7 p.9, Fig. 4e p.8 |

music_domain (brief rule 5): 12 links had no music_domain field and the audit names none; all are LLM evaluation or
serving works that do not study music, so each was set to false and logged once in wording_log: C11-R1
arxiv:2211.09110, arxiv:2405.14782, arxiv:2407.01502; C11-R2 arxiv:2501.10868, arxiv:2604.02460,
doi:10.1162/99608f92.5317da47; C11-R3 arxiv:2305.05176, arxiv:2407.01502, arxiv:2404.14618; C11-R4
doi:10.18653/v1/2024.findings-acl.664, doi:10.1162/99608f92.5317da47, doi:10.18653/v1/2024.emnlp-industry.91.
Every link now ends with an explicit boolean.

wording_log: 28 entries appended (14 field fixes, 2 author expansions, 12 music_domain); existing entries unchanged.

## Needs round-14 review
None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead
- line 761: current '- Stella Biderman, Hailey Schoelkopf, Lintang Sutawika, Leo Gao, Jonathan Tow, Baber Abbasi, et al. (2024). Lessons from the Trenches on Reproducible Evaluation of Language Models. arXiv preprint. arXiv:2405.14782. **Preprint.**' -> fix '- Stella Biderman, Hailey Schoelkopf, Lintang Sutawika, Baber Abbasi, Jessica Zosa Forde, Leo Gao, et al. (2024). Lessons from the Trenches on Reproducible Evaluation of Language Models. arXiv preprint (v3, 2026). arXiv:2405.14782. **Preprint.**' (arxiv:2405.14782; audit defect 2)
- line 957: current 'LLM call costs are not reliably bounded by the model itself, so the caller must cap spend before dispatch (Kapoor et al. 2025).' -> fix 'Agent designs that retry or sample repeatedly can raise LLM call costs without a natural bound and should be evaluated with cost controlled (Kapoor et al. 2025), so the caller caps spend before dispatch.' (arxiv:2407.01502; audit defect 1 and manuscript verdict minor)
- Not fixes (audit manuscript verdict false_match, empty fix, recorded for completeness): line 110 (ByteComposer, a different Liang et al. 2024; arxiv:2211.09110), line 827 (ChatDev reference entry; doi:10.1162/99608f92.5317da47 and arxiv:2305.05176), line 838 (Tam et al. reference entry; same two links).
