# RP-176 fixes for C13

Source audit: docs/lab/paper/archive/reread-audit/reread-C13.json (pin 541a5aa6). lit/C13.json was byte-identical to the pin before
these fixes, so every audit fix was applied as written. Page claims checked against the cached full texts:
Bergmann/Ferreira p. 1792 is in Sect. 2.2 (Sect. 3 Hypotheses starts p. 1794); MusPy Figs. 6-7 captions on PDF p. 5;
2511.17879 repetition penalty p. 6 and P7 remark p. 9; 2610.34477 Table 6 p. 13; 2606.20536 CoV 0.74 on pp. 6 and 8,
"76 cells" p. 8, Advice for Practitioners p. 10.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C13-R1 | doi:10.1145/3769106 | music_domain | applied | (missing) -> true |
| 2 | C13-R1 | doi:10.1007/s00521-018-3849-7 | music_domain | applied | (missing) -> true |
| 3 | C13-R1 | doi:10.1007/s10994-023-06309-w | locator | applied | Sect. 3 -> Sect. 2.2 Evaluation of music generation systems (p. 1792); verified in cached PDF |
| 4 | C13-R2 | doi:10.1007/s00521-018-3849-7 | music_domain | applied | (missing) -> true |
| 5 | C13-R2 | arxiv:2008.01951 | identity (version) | applied | preprint -> published (ISMIR 2020 proceedings version cached) |
| 6 | C13-R2 | arxiv:2008.01951 | locator | applied | Fig. 5 (p. 4) and Figs. 6-7 (p. 5); verified |
| 7 | C13-R2 | arxiv:2008.01951 | limitations | applied | the read file is the ISMIR 2020 proceedings version |
| 8 | C13-R2 | arxiv:2008.01951 | music_domain | applied | (missing) -> true |
| 9 | C13-R2 | ismir:2004-000240 | music_domain | applied | (missing) -> true |
| 10 | C13-R3 | arxiv:1611.02796 | music_domain | applied | (missing) -> true |
| 11 | C13-R3 | arxiv:2511.17879 | finding | applied | 'users described' -> 'one user-study participant (P7) said'; verified p. 9 |
| 12 | C13-R3 | arxiv:2511.17879 | locator | applied | adds Sec. 3.4 (p. 6) and Sec. 5 P7 (p. 9); verified |
| 13 | C13-R4 | arxiv:2108.13264 | manuscript (line 1928) | applied | manuscript-only defect; record unchanged; copied below for the lead |
| 14 | C13-R4 | doi:10.1007/s10994-023-06309-w | directness | applied | direct -> indirect (R4 link only; R1 link unchanged) |
| 15 | C13-R4 | arxiv:2610.34477 | locator | applied | adds Table 1 p. 4 and App. Table 6 p. 13; verified |
| 16 | C13-R4 | arxiv:2606.20536 | locator | applied | adds Sec. 4.1 (p. 6) and Sec. 4.4 (p. 8); verified |
| 17 | C13-R4 | arxiv:2606.20536 | limitations | applied | 'Sec. 6, item 2' -> 'Advice for Practitioners, item 2, p. 10'; verified |

Brief rule 5 (music_domain boolean on every link, audit silent), each logged in wording_log:
C13-R1 links arxiv:1511.01844 -> false (images); C13-R3 links arxiv:2210.10760 -> false, arxiv:2201.03544 -> false;
C13-R4 links arxiv:2108.13264 -> false, doi:10.1136/bmj.b2393 -> false; C13-R1 contrary arxiv:1611.02796 -> true,
arxiv:2008.01307 -> true; C13-R3 contrary doi:10.52202/068431-0687 -> false; C13-R3 contrary arxiv:2402.04229 string
'audio text-to-music generation (MusicLM tokens)' -> true. removed_links/removed_contrary entries left as historical.

Not defects (manuscript false_match verdicts, no action): arxiv:2008.01951 lines 1113 and 1178 name the MusPy toolkit,
not the paper.

## Needs round-14 review
None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead
- line 1928 (sentence spans 1927-1928): current 'The unknown values above change how the remaining results can be read (Agarwal et al. 2021; Sterne et al. 2009).' -> fix 'The unknown values above change how the remaining results can be read (Sterne et al. 2009), and the unstable bootstrap rankings above show that point comparisons of these metrics need interval estimates (Agarwal et al. 2021).' (arxiv:2108.13264; audit defect 1, major)
