# RP-176 fixes for C18

Source audit: docs/lab/paper/archive/reread-audit/reread-C18.json (pin 541a5aa6). lit/C18.json was unchanged since the pin for every
field below, so each fix was applied as written. Page and number fixes were checked against the cached PDFs
(pdftotext): Flexer 2009 "5 CONCLUSION" on PDF p.5, printed pp.63-64 on PDF pp.5-6; Savage 2015 PDF p.1 = p.162, Sec 4.2
and Table 1 on p.165, Sec 4.3 on p.166; EPJ DS 2025 Sec 6.1 p.25, Figure 10 p.26, Table 4 p.27; Batlle-Roca 2024 Sec 3.2
p.3, Figs. 5-6 p.5; album sequencing paper Fig. 5 caption: correct sequences divided by album length, 17% vs 9%;
Meredith 2023 (arXiv 2201.11085) defines F2T (translations) and F2STR (with
inversion, retrograde and scaling); the 0.61/0.69 values were not found in the extracted text (likely in a figure or
table image) and were kept from the audit. music_domain was already an explicit boolean (true) on every link.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C18-R1 | doi:10.5281/zenodo.849592 | locator | applied | Sec 5 moved to PDF pp.5-6 (printed pp.63-64) |
| 2 | C18-R1 | doi:10.5281/zenodo.849592 | limitations | applied | Flexer 2007 described as background, not counted for C18 |
| 3 | C18-R2 | doi:10.1007/978-3-031-34732-0_24 | finding | applied | gain attributed to F2T -> F2STR extension |
| 4 | C18-R2 | doi:10.5281/zenodo.1417134 | locator | applied | pages shifted one earlier (Table 1 pp.164-165, Sec 4.2 p.165, Sec 4.3 pp.166-167) |
| 5 | C18-R3 | doi:10.1080/09298215.2024.2423610 | entailment | applied | 17% vs 9% = correct adjacent pairs normalised by album length |
| 6 | C18-R3 | doi:10.1080/09298215.2024.2423610 | limitations | applied | same correction |
| 7 | C18-R3 | doi:10.1140/epjds/s13688-025-00531-3 | locator | applied | Sec 5.1-5.2 pp.20-23, Sec 6.1 p.25, Fig. 10 p.26, Table 4 p.27 |
| 8 | C18-R4 | arxiv:2407.14364 | locator | applied | Sec 3.2 p.3; Sec 4.1-4.2, Figs. 2-6 pp.4-5 |

Totals: applied 8, adapted 0, obsolete 0, declined 0. Eight wording_log entries appended; existing entries unchanged.

## Needs round-14 review
None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead
None (the audit records no manuscript-field defects and no manuscript[] verdict other than ok for C18).
