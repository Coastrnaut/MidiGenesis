# RP-176 fixes for C03

Source audit: docs/lab/paper/archive/reread-audit/reread-C03.json (21 links, 0 major, 2 minor, 0 counted changes). The current
lit/C03.json was byte-identical to the pin `541a5aa6` before these fixes, so both defects were applied as written.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|--------|----------|-------|---------------------------------------------|------|
| 1 | C03-R1 | doi:10.1145/3108242 | locator | applied | 'Sec 2.2.3 (arXiv p.16)' -> "Sec 2.2.2, 'Cadences' paragraph (arXiv p.16)"; checked in arxiv-1812.04186.pdf: the Cadences paragraph closes Sec 2.2.2 (Harmonizing chorales) on PDF p.16, Sec 2.2.3 starts below it |
| 2 | C03-R2 | doi:10.5281/zenodo.851176 | finding | applied | 'three replayed participant trajectories' -> 'three replayed mouse-generated trajectories of a virtual participant (offline test harness)'; checked in zenodo-851177-aspromallis2016.pdf Sec 4 p.6: mouse movement served as proxy for a virtual participant, a test harness replayed offline-recorded data |

music_domain: every link in lit/C03.json already ends with an explicit boolean (17 true, 6 false); the audit
confirmed each recorded value; no change.

## Needs round-14 review

None (no defect has `changes_counted: true` or fix_kind uncount_via_review).

## Manuscript fixes for the lead

None. The audit records 55 manuscript checks with `manuscript_non_ok: 0`. The 11 `false_match` verdicts (Herremans
and Sörensen 2013 eswa at lines 151, 223, 1144, 1244 matched to 'Herremans et al. 2017'; ComposerX
arxiv:2404.18081 at lines 112, 121, 1045, 1072, 1074, 1111, 2130 where the sentence reports another paper's
comparison or states that none was run) are matcher artefacts with an empty fix, not manuscript defects.
