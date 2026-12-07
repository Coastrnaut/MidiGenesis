# RP-176 fixes for C17

Source audit: docs/lab/paper/archive/reread-audit/reread-C17.json (pin 541a5aa6). lit/C17.json was unchanged since the pin, so every
record fix was applied as written. 12 defects: 9 record fixes applied (plus the arXiv version field of the
arxiv:2010.07518 link under R2 and R3, per brief rule 6), 3 manuscript/reference items passed to the lead.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C17-R1 | doi:10.5281/zenodo.4245389 | finding | applied | medium/long-term SI deficit only; short-term SI 0.18-0.27 vs 0.36; piece rated highest on structureness |
| 2 | C17-R1 | doi:10.1109/tmm.2022.3161851 | entailment | applied | no ranking of aspects; theme timing across sections not learned (Sec VII-B) |
| 3 | C17-R1 | arxiv:2209.00182 | manuscript (line 937) | passed to lead | manuscript not edited; see below |
| 4 | C17-R2 | arxiv:2010.07518 | identity (venue) | applied | CSMC-MuMe 2020 footnote verified on PDF p.1; version set to "arXiv v1 (author's version of the CSMC-MuMe 2020 proceedings paper; Version of Record not read)" |
| 5 | C17-R2 | arxiv:2010.07518 | reference (line 767) | passed to lead | manuscript reference entry not edited; see below |
| 6 | C17-R2 | doi:10.5281/zenodo.1415037 | locator | applied | Table 2 on PDF p.6; Secs 4.1-4.2 on PDF p.4 |
| 7 | C17-R3 | arxiv:2010.07518 | identity (venue) | applied | same fix and version update as #4 |
| 8 | C17-R3 | arxiv:2010.07518 | reference (line 767) | passed to lead | same reference entry as #5 |
| 9 | C17-R3 | arxiv:2210.02829 | finding | applied | quotation now verbatim "connect the contexts fluently" (checked in cached PDF, Sec 6, p.6) |
| 10 | C17-R3 | doi:10.30535/mto.17.1.8 | locator | applied | note 5 (87% agreement) verified on PDF p.15; Table 4 absent from cached PDF |
| 11 | C17-R4 | doi:10.1109/taffc.2017.2737984 | entailment | applied | tonal tension, not energy; separation by construction |
| 12 | C17-R4 | arxiv:2511.19342 | finding | applied | Table 1 (PDF p.8) checked: instrument F1 0.82 -> 0.86, groove 0.52 -> 0.56 at 8 bars |

music_domain: all 27 reason links already carry explicit booleans; no change.

## Needs round-14 review

None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead

- line 937: current 'In real pop songs, phrase and section boundaries are marked by cadential harmony and long notes (S. Dai et al. 2020; S. Dai et al. 2022).' -> fix 'In real pop songs, phrase and section boundaries are marked by cadential harmony (S. Dai et al. 2020; S. Dai et al. 2022) and long notes (S. Dai et al. 2020).' (arxiv:2209.00182; audit defect 1 of that link)
- line 767: current '- Shuqi Dai, Huan Zhang and Roger B. Dannenberg (2020). Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm and Harmony in Popular Music. arXiv preprint. arXiv:2010.07518. **Preprint.**' -> fix '- Shuqi Dai, Huan Zhang and Roger B. Dannenberg (2020). Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm and Harmony in Popular Music. Proceedings of the 2020 Joint Conference on AI Music Creativity (CSMC-MuMe 2020). arXiv:2010.07518 (author's version read).' (arxiv:2010.07518; audit defect 2 under C17-R2 and again under C17-R3, one edit)
