# RP-176 fixes for C09

Source audit: docs/lab/paper/archive/reread-audit/reread-C09.json (15 links, 0 major, 9 minor, 0 counted changes, 0 manuscript
non-ok). lit/C09.json was unchanged since the audit pin 541a5aa6, so every fix applied as written. Page, number and
wording claims in the fixes were checked against the cached PDFs (manifest.json paths) before applying.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|--------|----------|-------|---------------------------------------------|------|
| 1 | C09-R1 | url:jimgray.azurewebsites.net/papers/thetransactionconcept.pdf | locator | applied | gray1981.pdf: Fig 3 on TR p.11 (PDF p.13), Fig 5 on TR p.14 (PDF p.16) |
| 2 | C09-R2 | doi:10.1145/568513.568515 | music_domain | applied | true (MOODS music-score editor) |
| 3 | C09-R2 | doi:10.1145/3635636.3656195 | music_domain | applied | true (SHARP live-coding music) |
| 4 | C09-R2 | arxiv:2611.29225 | finding | applied | Table 3 checked: turn 3 restored original notes and harmony; turn 10 restored prior content after a track transposition |
| 5 | C09-R2 | arxiv:2611.29225 | music_domain | applied | true (symbolic music web DAW) |
| 6 | C09-R3 | doi:10.14778/2947618.2947619 | locator | applied | maddox2016.pdf: Sec 2.2.2 on PDF p.3 (printed 626); Sec 3.3 heading and branch-point isolation on PDF p.6 (printed 629) |
| 7 | C09-R3 | doi:10.1145/568513.568515 | music_domain | applied | true |
| 8 | C09-R3 | doi:10.1145/3635636.3656195 | music_domain | applied | true |
| 9 | C09-R4 | doi:10.3233/DS-210053 | identity (version) | applied | version now names the author manuscript; cached PDF is 44 pages without journal pagination, so locators are PDF pages |
| 10 | C09-R4 | doi:10.3233/DS-210053 | counterevidence | applied | rocrate.pdf: Sec 5.3 'Packaging Workflows'; six-month Docker Hub retention and transitive Conda dependency versions on PDF p.26 |
| 11 | C09-R4 | url:usenix.org/legacy/event/atc11/tech/final_files/GuoEngler.pdf | limitations | applied | guo2011-cde.pdf: "18 CDE packages" (108 configurations); Table 2 caption stars mark first-author packages; "five CDE packages we created" |

Additional rule-5 normalisation (brief step 5; audit silent, work is not a music study): music_domain set to false
and logged once per link for C09-R1 doi:10.1145/289.291, C09-R1 and C09-R2 Gray 1981, C09-R2 and C09-R3 Decibel,
C09-R2 doi:10.1145/1084805.1084812, C09-R3 OrpheusDB, C09-R4 RO-Crate, Docker (doi:10.1145/2723872.2723882), CDE
and ReproZip (doi:10.29173/iq969). Every link in lit/C09.json now carries an explicit boolean music_domain.

22 wording_log entries appended (11 audit fixes, 11 normalisations); existing entries unchanged.

## Needs round-14 review
None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead
None (all 15 manuscript checks ok).
