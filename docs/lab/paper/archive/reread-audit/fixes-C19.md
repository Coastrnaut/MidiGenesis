# RP-176 fixes for C19

Source audit: docs/lab/paper/archive/reread-audit/reread-C19.json (17 links, 6 minor links, 9 defects, 0 major, 0 changes counted).
lit/C19.json was unchanged since the audit pin 541a5aa6, so every fix was applied as written. Checked against the
cached texts: Agnew et al. Table 1 sits on printed p. 29 (p. 28 ends before it); FMA/Jamendo "covered under several
Creative Commons and other licenses, including many that prohibit commercial use and derivatives" (Sec 4.3); Liu et al.
tune BMM-Det on the MPD-Set training part, and for the baselines say only "For each baseline, we tune the hyperparameter";
Yin et al. p. 13 say the cardinality score "does not consider distinctiveness"; Pichot et al. raise Simonton (2017)
asking why novelty and value cannot be added or multiplied into one score and answer it from factor-analysis principles.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C19-R2 | doi:10.1007/s42979-022-01220-y | finding | applied | distinctiveness now attributed to the authors' musicological inspection, not to the report (audit defect 1) |
| 2 | C19-R2 | doi:10.1007/s42979-022-01220-y | music_domain | applied | absent -> true (audit defect 2) |
| 3 | C19-R2 | doi:10.1007/s10618-022-00835-2 | music_domain | applied | absent -> true (audit defect 1) |
| 4 | C19-R2 | arxiv:2107.09889 | limitations | applied | baseline tuning data marked as not stated (audit defect 1) |
| 5 | C19-R3 | doi:10.1609/aies.v8i1.36528 | locator | applied | Table 1 moved to p. 29 (audit defect 1) |
| 6 | C19-R3 | doi:10.1609/aies.v8i1.36528 | finding | applied | "per-item Creative Commons terms" replaced by the source's wording (audit defect 2) |
| 7 | C19-R3 | doi:10.1609/aies.v8i1.36528 | music_domain | applied | absent -> true (audit defect 3) |
| 8 | C19-R4 | doi:10.3389/fnins.2017.00147 | music_domain | applied | absent -> true (audit defect 1) |
| 9 | C19-R4 | doi:10.31234/osf.io/wtd8n | counterevidence | applied | now states the Simonton (2017) objection and the authors' conceptual answer (audit defect 1) |

Brief rule 5 (audit silent, music_domain absent), each logged in wording_log: doi:10.1007/s10723-006-9055-3 false,
doi:10.1002/cpe.3035 false, doi:10.1145/3358664.3358671 true, doi:10.1162/comj_a_00359 true,
doi:10.1038/s42256-024-00878-8 false, doi:10.1145/3458723 false, doi:10.1007/s11023-007-9066-2 false,
arxiv:2405.00492 false. All 21 links now carry a boolean music_domain.

## Needs round-14 review
None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead
None. The only manuscript entry not marked ok is line 848 (arxiv:2107.09889), verdict false_match: the hit is the
reference entry of Yeh et al. 2021 (co-author Liu, a different work); the audit gives no fix and counts it as 0
manuscript_non_ok.
