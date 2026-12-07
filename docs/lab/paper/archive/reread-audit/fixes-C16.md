# RP-176 fixes for C16

Source audit: docs/lab/paper/archive/reread-audit/reread-C16.json (pin 541a5aa6). lit/C16.json was unchanged since the pin, so every
record fix compared current == pinned. Each change has one wording_log entry dated 2026-12-04.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C16-R1 | doi:10.1145/3394171.3413671 | music_domain | applied | missing -> true |
| 2 | C16-R1 | doi:10.1007/s00521-018-3708-6 | identity (version) | applied | 'published' -> author manuscript read, published version NCA 31:1793-1804; audit's "unpaginated" worded as "no journal pagination" because the cached manuscript carries its own running page numbers |
| 3 | C16-R1 | doi:10.1007/s00521-018-3708-6 | finding | applied | checked against cached PDF Sec 4.3 (manuscript p. 17): FF - M almost identical for P T1 (7/8); only FF - Full captured kicks for P T3 (17/16), hi-hat density missed; "Metrical information is very crucial" |
| 4 | C16-R1 | doi:10.1007/s00521-018-3708-6 | music_domain | applied | missing -> true |
| 5 | C16-R1 | arxiv:2201.10936 | limitations | applied | 'Lakh MIDI is mostly 4/4' marked as curator background; cached PDF reports no time-signature distribution |
| 6 | C16-R1 | arxiv:2201.10936 | music_domain | applied | missing -> true |
| 7 | C16-R1 | arxiv:2201.10936 | reference (manuscript line 829) | declined (record) | manuscript field; not edited here, listed for the lead below |
| 8 | C16-R2 | doi:10.1145/3394171.3413721 | music_domain | applied | missing -> true |
| 9 | C16-R2 | arxiv:2210.06007 | music_domain | applied | missing -> true |
| 10 | C16-R2 | arxiv:2407.10462 | music_domain | applied | 'symbolic' -> true |
| 11 | C16-R3 | arxiv:1905.06118 | music_domain | applied | missing -> true |
| 12 | C16-R3 | doi:10.3389/fdigh.2018.00025 | music_domain | applied | missing -> true |
| 13 | C16-R3 | doi:10.1007/s00521-018-3758-9 | locator | applied | cached arXiv v1: Sec 5.1.2 on p. 16, Sec 6.2 and Table 1 on p. 18 |
| 14 | C16-R3 | doi:10.1007/s00521-018-3758-9 | music_domain | applied | missing -> true |
| 15 | C16-R4 | ismir:2004-151 | music_domain | applied | missing -> true |
| 16 | C16-R4 | ismir:2004-165 | music_domain | applied | missing -> true |
| 17 | C16-R4 | doi:10.1007/s00521-018-3849-7 | music_domain | applied | missing -> true |
| 18 | C16-R4 | doi:10.3389/fdigh.2017.00020 | locator | applied | cached PDF: tempo-class ranges in Sec 1.3 on p. 5, Sec 2.1 starts p. 6, Tables 4-5 on p. 8 |

Additional brief rule 5 (not audit defects; links outside the audit's link list, music_domain absent):
- C16-R2 arxiv:2603.01101 (SyncTrack) music_domain missing -> true (studies multi-track music generation).
- C16-R2 doi:10.1109/waspaa.2019.8937261 (Lattner and Grachten, drum track generation) music_domain missing -> true.

After the fixes every link in lit/C16.json ends with a boolean music_domain.

## Needs round-14 review
None: no C16 defect has changes_counted true or fix_kind uncount_via_review.

## Manuscript fixes for the lead
- line 829: current '- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Generating Symbolic Music with Fine-Grained Artistic Control. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.' -> fix '- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Controllable Music Generation using Expert and Learned Features. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.' (arxiv:2201.10936; audit defect 3)
