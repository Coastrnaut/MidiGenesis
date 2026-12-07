# RP-176 fixes for C07

Source: docs/lab/paper/archive/reread-audit/reread-C07.json (pin 541a5aa6). lit/C07.json was byte-identical to the pinned text, so
every record fix was applied as written. Page, number and wording checks were made against the cached full texts
(kung1981.pdf, cs_0701157.pdf, gray1981.pdf, zenodo-23117392-seraedit_softwarex.md).

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C07-R1 | doi:10.1145/319566.319567 | locator | applied | Sec 3.3 starvation passage confirmed on journal p.220 (PDF p.8) |
| 2 | C07-R1 | doi:10.1145/319566.319567 | counterevidence | applied | source: restarted "without releasing the critical section semaphore", "equivalent to write-locking the entire database" (p.220) |
| 3 | C07-R1 | doi:10.1145/223784.223785 | locator | applied | H4 on TR p.6 (PDF p.7); First-committer-wins in Sec 4.2 on TR p.7 (PDF p.8) confirmed |
| 4 | C07-R1 | doi:10.1016/j.softx.2026.103158 | finding | applied | Sec 3.2 confirms nine families on 20 sources, 180 invalid cases, all rejected after the dynamic_equals detector fix |
| 5 | C07-R1 | doi:10.1016/j.softx.2026.103158 | locator | applied | VALIDATOR_DETECTION_REPORT.md reference removed (not in cached text) |
| 6 | C07-R1 | doi:10.1016/j.softx.2026.103158 | music_domain | applied | null -> true |
| 7 | C07-R1 | doi:10.1016/j.softx.2026.103158 | manuscript (line 132) | applied (lead) | manuscript not edited; listed below |
| 8 | C07-R2 | url:jimgray.azurewebsites.net/papers/thetransactionconcept.pdf | counterevidence | applied | Fig. 4 caption "must be deferred until commit" on printed p.13 (PDF p.15) confirmed; "real actions" introduced on printed p.2 |
| 9 | C07-R2 | doi:10.1016/j.softx.2026.103158 | music_domain | applied | null -> true |
| 10 | C07-R3 | url:cs.purdue.edu/homes/bb/cs542-20spr/readings/cc/granularity-locks.pdf | manuscript (line 975) | applied (lead) | manuscript not edited; listed below |
| 11 | C07-R4 | doi:10.1016/j.softx.2026.103158 | music_domain | applied | null -> true |
| 12 | C07-R4 | doi:10.1016/j.softx.2026.103158 | manuscript (line 1101) | applied (lead) | manuscript not edited; listed below |

Brief rule 5 (not audit defects): the remaining 14 links with music_domain absent or null were set to an explicit
boolean and logged once per link in wording_log: true for doi:10.1145/568513.568515 (R1, R3), arxiv:2611.29225 (R2)
and doi:10.1016/j.softx.2026.103158 (R3); false for the database, recovery and groupware works.

Totals: 12 defects; 9 record fixes applied, 3 manuscript items for the lead, 0 adapted, 0 obsolete, 0 declined.

Observation (no change made): C07-R3 SeraEdit locator still cites "VALIDATOR_DETECTION_REPORT.md (protected_edit
20/20)", the same uncached document the audit flagged under C07-R1; the audit did not read that link, so it was left
for the lead.

## Needs round-14 review
None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead
- line 132: current 'Its R1 manuscript reports all 180 constructed invalid patches rejected, 3 of 20 valid controls also rejected, and 34 of 110 live-model tasks wrongly refused.' -> fix 'Its R1 manuscript reports all 180 constructed invalid patches rejected after one detector fix, 3 of 20 valid controls also rejected, and 34 of 110 live-model tasks wrongly refused.' (doi:10.1016/j.softx.2026.103158; audit C07-R1 defect 4)
- line 975: current 'Locks on hierarchical units, such as a track over its notes, keep other actors from modifying the locked unit, and lock granularity sets the trade-off between protection and permitted edits (Gray et al. 1976).' -> fix 'Locks on hierarchical units, such as a track over its notes, keep other actors from modifying the locked unit, and lock granularity trades concurrency against locking overhead (Gray et al. 1976); by analogy, a coarser lock also refuses more permitted edits.' (url:cs.purdue.edu/homes/bb/cs542-20spr/readings/cc/granularity-locks.pdf; audit C07-R3 defect 1)
- line 1101: current 'It also reports that, with one live model on development tasks, the full SeraEdit pipeline changed no non-target content but erroneously refused 34 of 110 tasks.' -> fix 'It also reports that, with one live model on development tasks, none of the 73 scores the full SeraEdit pipeline produced had a measured non-target change, but the pipeline erroneously refused 34 of 110 executable tasks.' (doi:10.1016/j.softx.2026.103158; audit C07-R4 defect 2)
- line 846: audit manuscript verdict false_match (Pengfei Gao in the Yang et al. 2026 reference, a different work than SeraEdit's Yuan Gao); no fix needed, listed for completeness.
