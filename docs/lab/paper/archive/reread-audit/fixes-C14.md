# RP-176 fixes for C14

Source audit: docs/lab/paper/archive/reread-audit/reread-C14.json (15 links, 11 ok, 4 minor, 0 major, 0 counted changes,
13 manuscript checks all ok). lit/C14.json was unchanged since the audit pin 541a5aa6, so every fix applied as written.
Pages and wording were checked against the cached full texts (arXiv 1505.07881 v1, arXiv 1403.5607, arXiv 2504.08721
v1, BMJ b2393 XML). All 24 links already carried a boolean music_domain; no music_domain or version changes were needed.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|--------|----------|-------|---------------------------------------------|------|
| 1 | C14-R4 | doi:10.1007/s11081-023-09839-3 | locator | applied | Checked: failure sentence p. 2; Sec 2.4 heading p. 8, text continues p. 9; NUSH case-study entry p. 11; Sec 3.2 heading p. 12 with the extreme-barrier/extended-value sentence on p. 13 (arXiv v1 pages) |
| 2 | C14-R4 | doi:10.1136/bmj.b2393 | finding | applied | Checked: source says complete-case analyses may be biased when data are MAR but not MCAR, and that MAR cannot be distinguished from MNAR using observed data |
| 3 | C14-R4 | arxiv:1403.5607 | locator | applied | Checked: Figure 2 (both panels) on PDF p. 9; Secs 4.2 and 4.3 begin on p. 10 |
| 4 | C14-R4 | doi:10.2514/6.2024-4401 | limitations | applied | Checked: Table 2 (p. 10) has one multi-objective row (MO/H/HC Rosenbrock); Table 4 caption says averaged over all test problems |

Totals: 4 applied, 0 adapted, 0 obsolete, 0 declined. One wording_log entry added per fix.

## Needs round-14 review

None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead

None (all 13 manuscript checks returned ok; no manuscript or reference_entry defects).
