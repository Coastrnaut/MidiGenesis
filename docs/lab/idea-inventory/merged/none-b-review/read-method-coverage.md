
## Coverage summary after the gap reading (2026-12-11)

All 259 ranges of read-method-lead.tsv have now been read directly. The table gives yes/no and the method per range; "yes" means every line of the range at pin f91f77541 was read line by line in that range or in an overlapping range of the same file, with the exceptions in the note column.

Counts by source: lead step 2 (reader batches b1..b4) 45; part 1/2/3 files 185 (some ranges read in two parts at the cut rows); gap file (read-method-gap-lead.tsv) 29. Read directly: yes 259, no 0.

Gap reading: 29 ranges, 17833 lines read now, 4438 range lines already read directly elsewhere (cited per range); 8 of the 29 needed no new reading. Asks and proposals G-01..G-24 are in read-method-gap-lead.tsv and read-method-proposals-gap.tsv.

### For Codex to rule: what was not read line by line

1. Part 3 readers p3d and p3g read every line but skipped only bibliographic metadata fields (doi, url, authors, cache hashes and similar keys), as stated in the read-method-p3-lead.tsv header. Those fields cannot hold a product ask, but they were not read word for word. Affected ranges (42; 40 of them were read only by p3d/p3g, the other 2 were also read in full by part 1 or 2):
   - paper/evidence/literature/redteam-C02.json:1-509 (reader batch p3d); also read in full, bibliographic fields included, by p1 reader g3
   - paper/evidence/literature/redteam-C05.json:1-951 (reader batch p3d)
   - paper/evidence/literature/redteam-C03.json:1-1114 (reader batch p3d)
   - paper/evidence/literature/candidates/scout-contra/C13.json:1-31 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-contra/C18.json:1-31 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-music/C02-R1.json:1-54 (reader batch p3g)
   - paper/evidence/literature/review-round6-C09.json:1-64 (reader batch p3g)
   - paper/evidence/literature/review-round7-C18.json:1-64 (reader batch p3g)
   - paper/evidence/literature/review-round6-C19.json:1-65 (reader batch p3g)
   - paper/evidence/literature/review-round7-C17.json:1-66 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-sys/C12-R2.json:1-80 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-repro/C20-R4.json:1-106 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-sys/C10-R2.json:1-106 (reader batch p3g)
   - paper/evidence/literature/redteam-C03-R3.json:1-357 (reader batch p3d)
   - paper/evidence/literature/redteam-C06.json:1-727 (reader batch p3d)
   - paper/evidence/literature/redteam-C04.json:1-989 (reader batch p3d)
   - paper/evidence/literature/candidates/scout-music/C18-R1.json:1-28 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-repro/C09-R1.json:1-28 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-music/C17-R4.json:1-28 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-eval/C19-R2-offscope.json:1-29 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-contra/C03.json:1-31 (reader batch p3g)
   - paper/evidence/literature/review-round6-C08.json:1-31 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-contra/C07.json:1-31 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-contra/C12.json:1-31 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-contra/C16.json:1-31 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-llm/search-log.jsonl:1-46 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-music/C18-R4.json:1-54 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-llm/C11-R1.json:1-54 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-music/C02-R2.json:1-54 (reader batch p3g)
   - paper/evidence/literature/review-round6-C13.json:1-55 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-contra/C06.json:1-60 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-hci/C06-R2.json:1-62 (reader batch p3g)
   - promoted.json:1-79 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-repro/C08-R4.json:1-80 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-llm/C11-R2.json:1-80 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-eval/C13-R4.json:1-83 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-hci/C04-R1.json:1-88 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-llm/C04-R4.json:1-106 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-llm/C06-R2.json:1-106 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-repro/C20-R1.json:1-106 (reader batch p3g)
   - paper/evidence/literature/candidates/scout-eval/C13-R3.json:1-110 (reader batch p3g)
   - paper/evidence/literature/redteam-C07.json:1-493 (reader batch p3d)
2. Lead step 2 (reader batch b1), paper/exp/x8-results.json:1-2951: lines 2730-2915 (185 input path to sha256 pairs) were pattern-checked, not read line by line.
3. Gap readers skipped nothing (bibliographic fields included); mg621-sentence/results.json and the four cycles report.json files were read in full, numeric records included.

| range | read directly | method | note |
|---|---|---|---|
| paper/evidence/literature/review-round16-pl.json:1-237 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/review-round16-cc.json:1-64 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/C03.json:1-250 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C08.json:1326-1597 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C13.json:1351-1730 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/C09.json:461-925 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/C09.json:926-1395 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/C12.json:2131-2284 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/C19.json:1-160 | yes | lead step 2, reader batch b1 |  |
| paper/evidence/literature/C16.json:1-170 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/C10.json:2021-2200 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/C06.json:2311-2520 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C01.json:2536-2799 | yes | lead step 2, reader batch b1 |  |
| paper/evidence/literature/C07.json:1-280 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C06.json:866-1160 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C10.json:131-440 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/C19.json:1-340 | yes | lead step 2, reader batch b1 |  |
| paper/evidence/literature/C08.json:291-650 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C16.json:1531-1965 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/C09.json:1-460 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/C13.json:1341-1810 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/review-C07-C08-C09-C20.json:1-661 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/review-round3-C08.json:1-132 | yes | lead step 2, reader batch b1 |  |
| paper/evidence/literature/C15.json:1-165 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/C05.json:2121-2376 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/review-round15-systems.json:1-274 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/review-round16-law.json:1-369 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C03.json:2061-2500 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C11.json:406-870 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/redteam-C19.json:1-508 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/redteam-C08.json:1-842 | yes | lead step 2, reader batch b2 |  |
| paper/exp/x8-results.json:1-2951 | yes | lead step 2, reader batch b1 | lines 2730-2915 (185 input path to sha256 pairs) pattern-checked, not read line by line |
| paper/evidence/literature/C10.json:1-130 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/candidates/scout-sys/C10-R3.json:1-132 | yes | lead step 2, reader batch b2 |  |
| paper/evidence/literature/C13.json:2401-2665 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/C05.json:2121-2390 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/C06.json:2036-2310 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C03.json:876-1160 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C07.json:876-1160 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C06.json:1-295 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/C10.json:756-1060 | yes | lead step 2, reader batch b3 |  |
| paper/evidence/literature/C05.json:579-885 | yes | p1 p1 reader g6 |  |
| paper/evidence/literature/C10.json:1391-1700 | yes | p1 p1 reader g2; p2 p2 reader g3 |  |
| paper/evidence/literature/C10.json:1701-2020 | yes | p1 p1 reader g2; p2 p2 reader g3 |  |
| paper/evidence/literature/C17.json:1511-1840 | yes | p1 p1 reader g4; p3 reader batch p3a |  |
| paper/evidence/literature/C08.json:651-997 | yes | p1 p1 reader g8; p2 p2 reader g1 |  |
| paper/evidence/literature/C18.json:1061-1410 | yes | p1 p1 reader g8; p3 reader batch p3b |  |
| paper/evidence/literature/C20.json:779-1135 | yes | p1 p1 reader g9; p3 reader batch p3c |  |
| paper/evidence/literature/C05.json:211-578 | yes | p1 p1 reader g6 |  |
| paper/evidence/literature/C19.json:703-1080 | yes | p1 p1 reader g7; p3 reader batch p3b |  |
| paper/evidence/literature/C15.json:1-380 | yes | p1 p1 reader g5; p2 p2 reader g8 |  |
| paper/evidence/literature/C01.json:2151-2535 | yes | p1 p1 reader g7 |  |
| paper/evidence/literature/C16.json:1580-1965 | yes | p1 p1 reader g7; p3 reader batch p3a |  |
| paper/evidence/literature/C20.json:1-390 | yes | p1 p1 reader g9; p3 reader batch p3c |  |
| paper/evidence/literature/C05.json:1716-2120 | yes | p1 p1 reader g6 |  |
| paper/evidence/literature/C13.json:2261-2665 | yes | p1 p1 reader g4; p2 p2 reader g6 |  |
| paper/evidence/literature/C10.json:1-409 | yes | p1 p1 reader g2; p2 p2 reader g3 |  |
| paper/evidence/literature/C19.json:1081-1495 | yes | p1 p1 reader g7; p3 reader batch p3b |  |
| paper/evidence/literature/C05.json:831-1260 | yes | p1 p1 reader g6 |  |
| paper/evidence/literature/C07.json:1351-1800 | yes | p1 p1 reader g6; p2 p2 reader g1 |  |
| paper/evidence/literature/C12.json:1386-1870 | yes | p1 p1 reader g9; p2 p2 reader g5 |  |
| paper/evidence/literature/C06.json:1351-1840 | yes | p1 p1 reader g8 |  |
| paper/evidence/literature/C07.json:856-1350 | yes | p1 p1 reader g6 |  |
| paper/evidence/literature/redteam-C02.json:1-509 | yes | p1 p1 reader g3; p3 reader batch p3d | p3 reader skipped bibliographic metadata keys only; another part read it in full |
| paper/evidence/literature/C01.json:1131-1670 | yes | p1 p1 reader g7 |  |
| paper/evidence/literature/C12.json:1181-1725 | yes | p1 p1 reader g9; p2 p2 reader g5 |  |
| paper/evidence/literature/review-C04-C05-C06-C11.json:1-625 | yes | p1 p1 reader g3; p3 reader batch p3c |  |
| paper/evidence/literature/C02.json:1-1698 | yes | p1 p1 reader g3 |  |
| paper/evidence/literature/C10.json:1-2390 | yes | p1 p1 reader g2; p2 p2 reader g3 |  |
| paper/evidence/literature/C03.json:1-3287 | yes | p1 p1 reader g1 |  |
| engineering/rounds/round6/style-bands-sources.json:564-575 | yes | lead step 2, reader batch b1 |  |
| engineering/rounds/round6/style-bands-sources.json:600-611 | yes | lead step 2, reader batch b1 |  |
| paper/evidence/literature/candidates/scout-contra/C11.json:1-60 | yes | lead step 2, reader batch b4 |  |
| paper/evidence/literature/candidates/scout-hci/C05-R1.json:1-62 | yes | lead step 2, reader batch b1 |  |
| paper/evidence/literature/review-round3-C07.json:1-133 | yes | p1 p1 reader g5; p3 reader batch p3f |  |
| paper/evidence/literature/C07.json:1441-1588 | yes | p1 p1 reader g6; p2 p2 reader g1 |  |
| paper/evidence/literature/review-round16-rse.json:1-174 | yes | p1 p1 reader g5; p3 reader batch p3f |  |
| paper/evidence/literature/review-round3-C09.json:1-174 | yes | p1 p1 reader g5; p3 reader batch p3f |  |
| paper/evidence/literature/C17.json:1841-2018 | yes | p1 p1 reader g4; p3 reader batch p3a |  |
| paper/evidence/literature/C15.json:1491-1679 | yes | p1 p1 reader g5; p2 p2 reader g8 |  |
| paper/evidence/literature/C10.json:2201-2390 | yes | p1 p1 reader g2; p2 p2 reader g3 |  |
| paper/evidence/literature/C13.json:2161-2400 | yes | p1 p1 reader g4; p2 p2 reader g6 |  |
| paper/evidence/literature/C06.json:2521-2775 | yes | p1 p1 reader g8 |  |
| paper/evidence/literature/C18.json:1411-1680 | yes | p1 p1 reader g8; p3 reader batch p3b |  |
| paper/evidence/literature/C07.json:1161-1440 | yes | p1 p1 reader g6 |  |
| paper/evidence/literature/C08.json:1-290 | yes | p1 p1 reader g8; p2 p2 reader g1 |  |
| paper/evidence/literature/C09.json:651-965 | yes | p1 p1 reader g6; p2 p2 reader g2 |  |
| paper/evidence/literature/C10.json:441-755 | yes | p1 p1 reader g2; p2 p2 reader g3 |  |
| paper/evidence/literature/C20.json:2251-2570 | yes | p1 p1 reader g9; p3 reader batch p3c |  |
| paper/evidence/literature/C12.json:81-415 | yes | p1 p1 reader g9; p2 p2 reader g5 |  |
| paper/evidence/literature/C14.json:1-350 | yes | p1 p1 reader g5; p2 p2 reader g7 |  |
| paper/evidence/literature/C15.json:381-730 | yes | p1 p1 reader g5; p2 p2 reader g8 |  |
| paper/evidence/literature/C14.json:351-710 | yes | p1 p1 reader g5; p2 p2 reader g7 |  |
| paper/evidence/literature/C19.json:1496-1865 | yes | p1 p1 reader g7; p3 reader batch p3b |  |
| paper/evidence/literature/C17.json:1-380 | yes | p1 p1 reader g4; p3 reader batch p3a |  |
| paper/evidence/literature/C11.json:341-750 | yes | p1 p1 reader g7; p2 p2 reader g4 |  |
| paper/evidence/literature/C05.json:886-1300 | yes | p1 p1 reader g6 |  |
| paper/evidence/literature/C18.json:1046-1460 | yes | p1 p1 reader g8; p3 reader batch p3b |  |
| paper/evidence/literature/C10.json:410-835 | yes | p1 p1 reader g2; p2 p2 reader g3 |  |
| paper/evidence/literature/C19.json:161-590 | yes | p1 p1 reader g7; p3 reader batch p3b |  |
| paper/evidence/literature/C19.json:591-1020 | yes | p1 p1 reader g7; p3 reader batch p3b |  |
| paper/evidence/literature/C14.json:1411-1844 | yes | p1 p1 reader g5; p2 p2 reader g7 |  |
| paper/evidence/literature/C20.json:1961-2395 | yes | p1 p1 reader g9; p3 reader batch p3c |  |
| paper/evidence/literature/C15.json:166-600 | yes | p1 p1 reader g5; p2 p2 reader g8 |  |
| paper/evidence/literature/C13.json:1811-2260 | yes | p1 p1 reader g4; p2 p2 reader g6 |  |
| paper/evidence/literature/C08.json:946-1405 | yes | p1 p1 reader g8; p2 p2 reader g1 |  |
| paper/evidence/literature/C04.json:219-680 | yes | p1 p1 reader g6 |  |
| paper/evidence/literature/C17.json:626-1090 | yes | p1 p1 reader g4; p3 reader batch p3a |  |
| paper/evidence/literature/C13.json:871-1340 | yes | p1 p1 reader g4; p2 p2 reader g6 |  |
| paper/evidence/literature/C16.json:621-1090 | yes | p1 p1 reader g7; p2 p2 reader g9 |  |
| paper/evidence/literature/C10.json:1256-1730 | yes | p1 p1 reader g2; p2 p2 reader g3 |  |
| paper/evidence/literature/C08.json:466-945 | yes | p1 p1 reader g8; p2 p2 reader g1 |  |
| paper/evidence/literature/C14.json:1331-1844 | yes | p1 p1 reader g5; p2 p2 reader g7 |  |
| paper/evidence/literature/C03.json:1376-1890 | yes | p1 p1 reader g1 |  |
| paper/evidence/literature/redteam-C09.json:1-563 | yes | p1 p1 reader g3; p3 reader batch p3e |  |
| paper/evidence/literature/C14.json:711-1330 | yes | p2 p2 reader g7 |  |
| engineering/rounds/round6/style-bands-sources.json:1-753 | yes | gap readers, 729 (1-563, 576-599, 612-753) read now; 24 already read directly elsewhere |  |
| paper/evidence/literature/redteam-C20.json:1-821 | yes | p3 reader batch p3f |  |
| paper/evidence/literature/redteam-C05.json:1-951 | yes | p3 reader batch p3d | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/redteam-C03.json:1-1114 | yes | p3 reader batch p3d | p3 reader skipped bibliographic metadata keys only |
| mg621-sentence/results.json:1-7784 | yes | gap readers, 7783 (1-7783) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/candidates/scout-contra/C13.json:1-31 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-contra/C18.json:1-31 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-music/C02-R1.json:1-54 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/review-round6-C09.json:1-64 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/review-round7-C18.json:1-64 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/review-round6-C19.json:1-65 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/review-round7-C17.json:1-66 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-sys/C12-R2.json:1-80 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/C01.json:2649-2730 | yes | gap check: all lines already read directly in C01.json:2536-2799@f91f77541 |  |
| paper/evidence/literature/C02.json:1-105 | yes | gap check: all lines already read directly in C02.json:1-1698@f91f77541 |  |
| paper/evidence/literature/candidates/scout-repro/C20-R4.json:1-106 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-sys/C10-R2.json:1-106 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/C20.json:1-175 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/C20.json:2751-2943 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/C01.json:2451-2648 | yes | gap check: all lines already read directly in C01.json:2151-2535@f91f77541; C01.json:2536-2799@f91f77541 |  |
| paper/evidence/literature/C02.json:1-220 | yes | gap check: all lines already read directly in C02.json:1-1698@f91f77541 |  |
| paper/evidence/literature/C01.json:311-550 | yes | gap readers, 240 (311-550) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C06.json:296-565 | yes | gap readers, 270 (296-565) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C06.json:1461-1745 | yes | gap check: all lines already read directly in C06.json:1351-1840@f91f77541 |  |
| paper/evidence/literature/C06.json:1746-2035 | yes | gap readers, 195 (1841-2035) read now; 95 already read directly elsewhere |  |
| paper/evidence/literature/C07.json:581-875 | yes | gap readers, 275 (581-855) read now; 20 already read directly elsewhere |  |
| paper/evidence/literature/C06.json:566-865 | yes | gap readers, 300 (566-865) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C06.json:1161-1460 | yes | gap readers, 190 (1161-1350) read now; 110 already read directly elsewhere |  |
| paper/evidence/literature/C18.json:1-320 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C19.json:1866-2186 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C01.json:1-325 | yes | gap readers, 325 (1-325) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C09.json:966-1290 | yes | p2 p2 reader g2 |  |
| paper/evidence/literature/C10.json:1061-1390 | yes | p2 p2 reader g3 |  |
| paper/evidence/literature/C11.json:1-340 | yes | p2 p2 reader g4 |  |
| paper/evidence/literature/C09.json:304-650 | yes | p2 p2 reader g2 |  |
| paper/evidence/literature/C18.json:321-673 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/redteam-C03-R3.json:1-357 | yes | p3 reader batch p3d | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/C13.json:546-920 | yes | p2 p2 reader g6 |  |
| paper/evidence/literature/C17.json:761-1140 | yes | p3 reader batch p3a |  |
| paper/evidence/literature/C17.json:381-760 | yes | p3 reader batch p3a |  |
| paper/evidence/literature/C01.json:1701-2085 | yes | gap readers, 385 (1701-2085) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C18.json:674-1060 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C13.json:151-545 | yes | p2 p2 reader g6 |  |
| paper/evidence/literature/C16.json:1181-1579 | yes | p3 reader batch p3a |  |
| paper/evidence/literature/C12.json:1726-2130 | yes | p2 p2 reader g5 |  |
| paper/evidence/literature/C11.json:1-405 | yes | p2 p2 reader g4 |  |
| paper/evidence/literature/C18.json:181-595 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C05.json:1261-1680 | yes | gap readers, 380 (1301-1680) read now; 40 already read directly elsewhere |  |
| paper/evidence/literature/C10.json:836-1255 | yes | p2 p2 reader g3 |  |
| paper/evidence/literature/C01.json:551-975 | yes | gap readers, 425 (551-975) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C13.json:1-430 | yes | p2 p2 reader g6 |  |
| paper/evidence/literature/C13.json:921-1350 | yes | p2 p2 reader g6 |  |
| paper/evidence/literature/C20.json:621-1050 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/C16.json:1091-1530 | yes | p3 reader batch p3a |  |
| paper/evidence/literature/C04.json:2621-3060 | yes | gap readers, 440 (2621-3060) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C15.json:1051-1490 | yes | p2 p2 reader g8 |  |
| paper/evidence/literature/C04.json:1111-1560 | yes | gap readers, 450 (1111-1560) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C18.json:596-1045 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C12.json:1-455 | yes | p2 p2 reader g5 |  |
| paper/evidence/literature/C17.json:1091-1560 | yes | p3 reader batch p3a |  |
| paper/evidence/literature/C14.json:921-1410 | yes | p2 p2 reader g7 |  |
| paper/evidence/literature/C02.json:865-1400 | yes | gap check: all lines already read directly in C02.json:1-1698@f91f77541 |  |
| paper/evidence/literature/C20.json:2396-2943 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/redteam-C15.json:1-558 | yes | p3 reader batch p3f |  |
| paper/evidence/literature/C02.json:1131-1698 | yes | gap check: all lines already read directly in C02.json:1-1698@f91f77541 |  |
| paper/evidence/literature/review-C01-C02-C03-C17.json:1-609 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/redteam-C17.json:1-636 | yes | p3 reader batch p3f |  |
| paper/evidence/literature/redteam-C11.json:1-663 | yes | p3 reader batch p3e |  |
| paper/evidence/literature/redteam-C13.json:1-714 | yes | p3 reader batch p3e |  |
| paper/evidence/literature/C03.json:197-920 | yes | gap check: all lines already read directly in C03.json:1-250@f91f77541; C03.json:1-3287@f91f77541; C03.json:1376-1890@f91f77541; C03.json:876-1160@f91f77541 |  |
| paper/evidence/literature/redteam-C06.json:1-727 | yes | p3 reader batch p3d | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/redteam-C18.json:1-806 | yes | p3 reader batch p3f |  |
| paper/evidence/literature/redteam-C10.json:1-823 | yes | p3 reader batch p3e |  |
| paper/evidence/literature/redteam-C12.json:1-837 | yes | p3 reader batch p3e |  |
| paper/evidence/literature/redteam-C04.json:1-989 | yes | p3 reader batch p3d | p3 reader skipped bibliographic metadata keys only |
| cycles/c05_arpeggio_register/report.json:1-1465 | yes | gap readers, 1465 (1-1465) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C11.json:1-1774 | yes | p2 p2 reader g4 |  |
| paper/evidence/literature/C09.json:1-1778 | yes | p2 p2 reader g2 |  |
| paper/evidence/literature/C07.json:1-2006 | yes | gap readers, 575 (281-855) read now; 1431 already read directly elsewhere |  |
| paper/evidence/literature/C12.json:1-2495 | yes | p2 p2 reader g5 |  |
| paper/evidence/literature/candidates/scout-music/C18-R1.json:1-28 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-repro/C09-R1.json:1-28 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-music/C17-R4.json:1-28 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-eval/C19-R2-offscope.json:1-29 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-contra/C03.json:1-31 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/review-round6-C08.json:1-31 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-contra/C07.json:1-31 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-contra/C12.json:1-31 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-contra/C16.json:1-31 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-llm/search-log.jsonl:1-46 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-music/C18-R4.json:1-54 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-llm/C11-R1.json:1-54 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-music/C02-R2.json:1-54 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/review-round6-C13.json:1-55 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-contra/C06.json:1-60 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-hci/C06-R2.json:1-62 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| promoted.json:1-79 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-repro/C08-R4.json:1-80 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-llm/C11-R2.json:1-80 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/C12.json:1-80 | yes | p2 p2 reader g5 |  |
| paper/evidence/literature/candidates/scout-eval/C13-R4.json:1-83 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-hci/C04-R1.json:1-88 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-llm/C04-R4.json:1-106 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-llm/C06-R2.json:1-106 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-repro/C20-R1.json:1-106 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/candidates/scout-eval/C13-R3.json:1-110 | yes | p3 reader batch p3g | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/C13.json:1-150 | yes | p2 p2 reader g6 |  |
| paper/evidence/literature/C19.json:2187-2345 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C09.json:1614-1778 | yes | p2 p2 reader g2 |  |
| paper/evidence/literature/C18.json:1-180 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C20.json:2571-2750 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/C11.json:1581-1774 | yes | p2 p2 reader g4 |  |
| paper/evidence/literature/C07.json:281-580 | yes | gap readers, 300 (281-580) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C12.json:416-740 | yes | p2 p2 reader g5 |  |
| paper/evidence/literature/C08.json:998-1325 | yes | p2 p2 reader g1 |  |
| paper/evidence/literature/C15.json:1131-1490 | yes | p2 p2 reader g8 |  |
| paper/evidence/literature/C19.json:341-702 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C17.json:1141-1510 | yes | p3 reader batch p3a |  |
| paper/evidence/literature/C20.json:391-778 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/C16.json:391-779 | yes | p2 p2 reader g9 |  |
| paper/evidence/literature/C16.json:1-390 | yes | p2 p2 reader g9 |  |
| paper/evidence/literature/C11.json:1186-1580 | yes | p2 p2 reader g4 |  |
| paper/evidence/literature/C15.json:731-1130 | yes | p2 p2 reader g8 |  |
| paper/evidence/literature/C16.json:780-1180 | yes | p2 p2 reader g9; p3 reader batch p3a |  |
| paper/evidence/literature/C07.json:1589-2006 | yes | p2 p2 reader g1 |  |
| paper/evidence/literature/C13.json:1731-2160 | yes | p2 p2 reader g6 |  |
| paper/evidence/literature/C11.json:751-1185 | yes | p2 p2 reader g4 |  |
| paper/evidence/literature/C19.json:1911-2345 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C12.json:741-1180 | yes | p2 p2 reader g5 |  |
| paper/evidence/literature/C17.json:181-625 | yes | p3 reader batch p3a |  |
| paper/evidence/literature/C20.json:176-620 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/C04.json:2171-2620 | yes | gap readers, 450 (2171-2620) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/C15.json:601-1050 | yes | p2 p2 reader g8 |  |
| paper/evidence/literature/C19.json:1021-1475 | yes | p3 reader batch p3b |  |
| paper/evidence/literature/C12.json:456-915 | yes | p2 p2 reader g5 |  |
| paper/evidence/literature/redteam-C16.json:1-484 | yes | p3 reader batch p3f |  |
| paper/evidence/literature/redteam-C07.json:1-493 | yes | p3 reader batch p3d | p3 reader skipped bibliographic metadata keys only |
| paper/evidence/literature/C11.json:871-1375 | yes | p2 p2 reader g4 |  |
| cycles/c07_bass_interval_band/report.json:1-562 | yes | gap readers, 562 (1-562) read now; 0 already read directly elsewhere |  |
| paper/evidence/literature/review-C10-C12-C13-C14.json:1-594 | yes | p3 reader batch p3c |  |
| paper/evidence/literature/redteam-C14.json:1-735 | yes | p3 reader batch p3e |  |
| cycles/c03_drums_electronic/report.json:1-989 | yes | gap readers, 989 (1-989) read now; 0 already read directly elsewhere |  |
| cycles/c04_sequence_stepwise/report.json:1-1105 | yes | gap readers, 1105 (1-1105) read now; 0 already read directly elsewhere |  |
