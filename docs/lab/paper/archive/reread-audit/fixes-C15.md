# RP-176 fixes for C15

Source audit: docs/lab/paper/archive/reread-audit/reread-C15.json (pin 541a5aa6). All 21 links in lit/C15.json were byte-identical to
the pin, so every applied fix used the audit text as written. Each change has a wording_log entry.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C15-R1 | doi:10.1080/09298215.2021.1873392 | identity (version) | applied | version now 'preprint (arXiv:2001.02360v3, author version of the JNMR article) read' (defect 1) |
| 2 | C15-R1 | doi:10.1080/09298215.2021.1873392 | music_domain | applied | added true (defect 2) |
| 3 | C15-R1 | arxiv:2010.07518 | music_domain | applied | added true |
| 4 | C15-R1 | doi:10.1109/access.2021.3065831 | music_domain | applied | added true |
| 5 | C15-R1 | doi:10.2197/ipsjjip.34.998 | locator | applied | checked against cached PDF: Sec 2.3 on p. 1000, Sec 4.4 on p. 1003, Table 2 on p. 1004 |
| 6 | C15-R2 | doi:10.1109/tmm.2022.3161851 | identity (version) | applied | version now 'preprint (arXiv:2111.04093) read; published in IEEE Transactions on Multimedia 25' (defect 1) |
| 7 | C15-R2 | doi:10.1109/tmm.2022.3161851 | music_domain | applied | added true (defect 2) |
| 8 | C15-R2 | arxiv:2208.14345 | music_domain | applied | added true |
| 9 | C15-R2 | ismir:2013-161 | music_domain | applied | added true |
| 10 | C15-R3 | arxiv:2010.07518 | music_domain | applied | added true |
| 11 | C15-R3 | arxiv:2008.01307 | music_domain | applied | added true |
| 12 | C15-R3 | arxiv:2208.14345 | music_domain | applied | added true |
| 13 | C15-R3 | doi:10.30535/mto.22.1.3 | locator | applied | checked against cached PDF: [6] defines acceleration/return/variation/contrast (pp. 2-3); [59] (74%, Ex. 36) and [60]-[61] on p. 14, [62] on p. 15 (defect 1) |
| 14 | C15-R3 | doi:10.30535/mto.22.1.3 | limitations | applied | note 15 says examples without a cited source "were transcribed by the author"; no "by ear" (defect 2) |
| 15 | C15-R4 | arxiv:1612.01010 | music_domain | applied | added true |
| 16 | C15-R4 | doi:10.1525/mp.2021.38.5.473 | music_domain | applied | added true |
| 17 | C15-R4 | doi:10.30535/mto.28.3.6 | music_domain | applied | added true |

Outside the audit (brief rule 5): C15-R1 arxiv:1907.05208 (melody generation study) had no music_domain; set true and
logged. Every link in lit/C15.json now carries a boolean music_domain. Audit link C15-R1 doi:10.5334/tismir.357 had no
defects.

Not changed, for the lead: C15-R2 doi:10.30535/mto.22.1.3 (same work as row 14, not named by the audit) still says
"partly transcribed by ear (note 15)" in limitations, and its locator "[57]-[62] and [69] ... pp. 14-15 and 17" was not
audited. The same note-15 correction likely applies there; left for the lead because the brief limits fixes to links
the audit names.

## Needs round-14 review
None (0 defects with changes_counted true).

## Manuscript fixes for the lead
None (audit manuscript_non_ok 0 of 10 checks).
