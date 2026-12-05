# RP-176 fixes for C08

Source: audit/reread-C08.json (15 links, 20 defects: 1 major, 19 minor; 0 changes_counted). lit/C08.json was
byte-identical to the pin 541a5aa6, so every fix was applied as written. Checks against cached texts: Hajic et al. 2016
(hajic2016-ismir.pdf, Sec 3) gives the Spearman consensus bound as 0.814 (0.816 is the Pearson bound); Partitura
(2206.01071.pdf) has the score-structure sentence in the unnumbered Introduction on p.2, Sec 2.4 on p.5 ("fill in
missing information with plausible values, for instance, when loading a score from a MIDI file") and Sec 3.1 on p.6;
the Beyer and Dai cache is stamped arXiv:2410.00210v1.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C08-R1 | url:colinraffel.com/publications/ismir2016extracting.pdf | music_domain | applied | true |
| 2 | C08-R1 | arxiv:2008.01951 | music_domain | applied | true |
| 3 | C08-R1 | arxiv:2206.01071 | music_domain | applied | true |
| 4 | C08-R2 | url:colinraffel.com/publications/ismir2016extracting.pdf | music_domain | applied | true |
| 5 | C08-R2 | doi:10.1145/3394171.3413671 | music_domain | applied | true |
| 6 | C08-R2 | arxiv:2310.08497 | music_domain | applied | true |
| 7 | C08-R2 | doi:10.48550/arxiv.2410.00210 | identity (version) | applied | version = "preprint (arXiv 2410.00210v1 read; published at ISMIR 2024)"; v1 stamp checked in cache |
| 8 | C08-R2 | doi:10.48550/arxiv.2410.00210 | music_domain | applied | true |
| 9 | C08-R3 | arxiv:2008.01951 | music_domain | applied | true |
| 10 | C08-R3 | arxiv:2206.01071 | locator | applied | "Introduction (unnumbered, arXiv p.2); Sec 2.4 (arXiv p.5); Sec 3.1 (arXiv p.6)"; pages checked |
| 11 | C08-R3 | arxiv:2206.01071 | finding | applied | inference limited to pitch spelling, voices and key estimation, per Sec 2.4/3.1 |
| 12 | C08-R3 | arxiv:2206.01071 | music_domain | applied | true |
| 13 | C08-R3 | url:ismir2010.ismir.net/proceedings/ismir2010-108.pdf | music_domain | applied | true |
| 14 | C08-R3 | doi:10.48550/arxiv.2410.00210 | identity (version) | applied | same version string as row 7 |
| 15 | C08-R3 | doi:10.48550/arxiv.2410.00210 | music_domain | applied | true |
| 16 | C08-R4 | doi:10.1145/3358664.3358671 | music_domain | applied | true |
| 17 | C08-R4 | doi:10.5281/zenodo.1418160 | finding (major) | applied | consensus ceiling "about 0.82" -> "about 0.81" (Spearman 0.814 in source) |
| 18 | C08-R4 | doi:10.5281/zenodo.1418160 | music_domain | applied | true |
| 19 | C08-R4 | doi:10.1007/978-3-031-70552-6_4 | music_domain | applied | true |
| 20 | C08-R4 | doi:10.1145/3273024.3273027 | music_domain | applied | true |

Brief rule 5 (not audit defects): six further links had no music_domain field and were not named by the audit; each
was set to true (all study music) and logged once in wording_log: C08-R1 doi:10.1017/S1355771806001543;
C08-R2 doi:10.5281/zenodo.3527749; C08-R4 url:ismir2018.ismir.net/doc/pdfs/148_Paper.pdf;
C08-R4 url:colinraffel.com/publications/ismir2014mir_eval.pdf; C08-R4 url:music-encoding.org/.../MEC2019 translation
abstract; C08-R4 doi:10.1038/s41597-025-04976-z. Every link in lit/C08.json now ends with an explicit boolean.

## Needs round-14 review
None (no defect has changes_counted true or fix_kind uncount_via_review; no verdict, directness or count changed).

## Manuscript fixes for the lead
None needed. The audit's 8 manuscript checks record 0 non-ok verdicts in its totals; the per-link entries marked
false_match carry an empty fix and are not citations of the linked works:
- line 1113: current 'M6(GPT)3 reports MusPy statistics.' -> no fix (arxiv:2008.01951; tool name, not a citation)
- line 1178: current '| M6(GPT)3 | Plan (JSON song template) | ... | Listening test + MusPy statistics | No |' -> no fix (arxiv:2008.01951; tool name)
- line 1140: current 'We found no work in which an LLM writes music21, LilyPond, ...' -> no fix (url:ismir2010.ismir.net/proceedings/ismir2010-108.pdf; names the toolkit, not a citation)
