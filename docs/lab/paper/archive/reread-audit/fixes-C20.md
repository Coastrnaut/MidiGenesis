# RP-176 fixes for C20

Audit: docs/lab/paper/archive/reread-audit/reread-C20.json (pin 541a5aa6). lit/C20.json had no change since the pin, so every
record fix was applied as written. Numbers checked against the cached texts: Samuel and Mietchen arXiv 2308.07333v1
Results "Exceptions" (9,100 notebooks with exceptions; 6,588 (41.65%) failed with ModuleNotFoundError/ImportError, i.e.
of 15,817; Fig. 19 order ModuleNotFoundError, FileNotFoundError, ImportError); mirdata Sec. 4.1 "The Beatles Dataset"
holds the audio-copy checksum result.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|--------|----------|-------|---------------------------------------------|------|
| 1 | C20-R1 | doi:10.1038/s41597-022-01143-6 | entailment | applied | "non-replication" -> "failed re-execution of shared research code" |
| 2 | C20-R1 | doi:10.1038/s41597-022-01143-6 | music_domain | applied | unset -> false |
| 3 | C20-R1 | doi:10.1007/s10664-021-09961-9 | finding | applied | causal "so" removed; 4.9-15% stated as across execution modes and normalizations |
| 4 | C20-R1 | doi:10.1007/s10664-021-09961-9 | music_domain | applied | unset -> false |
| 5 | C20-R1 | doi:10.1093/gigascience/giad113 | finding | applied | major; 41.65% restated as 6,588 of the 15,817 notebooks (checked in cached text) |
| 6 | C20-R1 | doi:10.1093/gigascience/giad113 | counterevidence | applied | FileNotFoundError third -> second |
| 7 | C20-R1 | doi:10.1093/gigascience/giad113 | limitations | applied | full text read named as arXiv 2308.07333v1, not Europe PMC XML |
| 8 | C20-R1 | doi:10.1093/gigascience/giad113 | music_domain | applied | unset -> false |
| 9 | C20-R1 | doi:10.1093/gigascience/giad113 | reference (manuscript line 830) | declined | manuscript field; not edited here, copied to the lead list below |
| 10 | C20-R2 | url:colinraffel.com/publications/ismir2014mir_eval.pdf | music_domain | applied | unset -> true |
| 11 | C20-R2 | doi:10.1007/978-3-030-58595-2_41 | music_domain | applied | unset -> false |
| 12 | C20-R2 | doi:10.5281/zenodo.3527749 | locator | applied | Sec. 4.2 -> Sec. 4.1-4.2 (Beatles result is Sec. 4.1) |
| 13 | C20-R3 | doi:10.1145/3298689.3347058 | manuscript (line 592) | declined | manuscript field; copied to the lead list below |
| 14 | C20-R3 | doi:10.1145/3298689.3347058 | music_domain | applied | unset -> false |
| 15 | C20-R3 | arxiv:1707.05589 | manuscript (line 592) | declined | manuscript field; same sentence as #13, copied once below |
| 16 | C20-R3 | arxiv:1707.05589 | music_domain | applied | unset -> false |
| 17 | C20-R3 | doi:10.1007/978-3-030-58595-2_41 | music_domain | applied | unset -> false |
| 18 | C20-R4 | url:jmlr.org/papers/v22/20-303.html | music_domain | applied | unset -> false |
| 19 | C20-R4 | doi:10.1145/3351095.3372873 | music_domain | applied | unset -> false |

Rule 5 (links not named by the audit whose music_domain was unset), each logged once in wording_log:
- C20-R1 doi:10.1145/2723872.2723882 (Docker for reproducible research): false
- C20-R2 arxiv:2008.01951 (MusPy, symbolic music toolkit): true
- C20-R4 doi:10.1145/1084805.1084812 (data provenance survey): false

Every link in lit/C20.json now ends with a boolean music_domain. 19 wording_log entries appended; existing entries
unchanged.

## Needs round-14 review
None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead
- line 830: current '- Sheeba Samuel and Daniel Mietchen (2024). Computational reproducibility of Jupyter notebooks from biomedical publications. GigaScience 13, giad113. doi:10.1093/gigascience/giad113; arXiv:2209.04308.' -> fix '- Sheeba Samuel and Daniel Mietchen (2024). Computational reproducibility of Jupyter notebooks from biomedical publications. GigaScience 13, giad113. doi:10.1093/gigascience/giad113; arXiv:2308.07333.' (doi:10.1093/gigascience/giad113; audit defect 5; cached PDF header confirms arXiv:2308.07333v1)
- line 592: current 'Two earlier studies, run under their own protocols, delimit our hypotheses (Dacrema et al. 2019; Melis et al. 2018).' -> fix 'Two earlier studies in our repository, run under their own protocols, gave negative results, and negative findings delimit hypotheses (Dacrema et al. 2019; Melis et al. 2018).' (doi:10.1145/3298689.3347058 audit defect 1; arxiv:1707.05589 audit defect 1)
