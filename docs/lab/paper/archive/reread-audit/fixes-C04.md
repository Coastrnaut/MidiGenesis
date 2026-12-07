# RP-176 fixes for C04

Source audit: docs/lab/paper/archive/reread-audit/reread-C04.json (pin 541a5aa6). lit/C04.json was unchanged since the pin for every
defect field, so every record fix is `applied`. Numbers and locators were checked against the cached full texts
(MapCoder acl-2024.acl-long.269.pdf p.8-9 printed 4919/4920; self-planning arxiv-2303.06689 Table 1, Sec 3, Sec 4.4
Table 5; AECP arxiv-2610.06481 Sec 5 lines 0.471/0.521/28.2%/46%; Stechly arxiv-2402.08115v2 Table 1 Blocksworld 40%
to 55%; NP-Bench arxiv-2610.07261 Sec 5 "K = 3-15 seeds per cell"). No quotations were added.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C04-R1 | doi:10.5281/zenodo.14877425 | music_domain | applied | (missing) -> true (defect 1) |
| 2 | C04-R2 | doi:10.18653/v1/2024.acl-long.269 | finding | applied | planning-alone drop 12.5% (80.0% to 70.0%), 15.0% also without retrieval (defect 1) |
| 3 | C04-R2 | doi:10.18653/v1/2024.acl-long.269 | locator | applied | Table 8 on PDF p. 9, printed p. 4920 (defect 2) |
| 4 | C04-R2 | doi:10.1145/3672456 | finding | applied | Table 1 benchmarks and smaller MBPP gains named; HumanEval-X to Sec 4.4, Table 5 (defect 1) |
| 5 | C04-R2 | doi:10.1145/3672456 | limitations | applied | ground-truth plan generation Sec 4 -> Sec 3 (defect 2) |
| 6 | C04-R2 | arxiv:2610.06481 | finding | applied | free-form team average about 0.41 stated as derived from +28.2% (defect 1) |
| 7 | C04-R3 | arxiv:2402.08115 | finding | applied | "collapsed" -> fell in three of four domains; Blocksworld rose 40% to 55% (defect 1) |
| 8 | C04-R3 | arxiv:2402.08115 | limitations | applied | "Preprint (venue not verified)" -> published ICLR 2025, read copy arXiv v2 (defect 2) |
| 9 | C04-R4 | arxiv:2610.07261 | limitations | applied | K=5-15 -> K=3-15 seeds per cell; contract-migration cells K=5-15 (defect 1) |
| 10 | C04-R4 | arxiv:2601.13295 | manuscript (line 123) | applied (to lead list) | manuscript not edited; see below (defect 1, major) |
| 11 | C04-R4 | arxiv:2601.13295 | manuscript (line 1078) | applied (to lead list) | manuscript not edited; see below (defect 2, major) |

### music_domain sweep (brief rule 5; audit silent)
Absent or null `music_domain` set to `false` (none of these works studies music), each logged in `wording_log`:
C04-R1 doi:10.18653/v1/2024.acl-long.810 (ChatDev); C04-R1 doi:10.1145/3672459 (Self-collaboration);
C04-R1 doi:10.18653/v1/2024.naacl-long.15 (Solo Performance Prompting); C04-R2 arxiv:2308.00352 (MetaGPT);
C04-R2 doi:10.1145/3672459 (Self-collaboration); C04-R3 arxiv:2306.09896 (self-repair); C04-R3 arxiv:2402.08115
(Stechly et al.); C04-R4 arxiv:2610.07261 (NP-Bench); C04-R4 doi:10.1109/tse.2013.28 (Crystal). Every one of the 26
links in C04 now has a boolean `music_domain`.

## Needs round-14 review
None (no defect has `changes_counted: true` or fix_kind uncount_via_review).

## Manuscript fixes for the lead
- line 123: current 'At matched budgets or workloads, separate specialised agents gained only conditionally, with parity or loss in most comparisons (Khatua et al. 2026).' -> fix 'At the same workload, two coding agents that split the work between them succeeded less often than one agent doing all of it, for every model tested (Khatua et al. 2026).' (arxiv:2601.13295; audit defect 1, major: CooperBench reports Coop below Solo for every model, Sec 4, Fig. 4)
- line 1078: current 'At matched budgets or workloads, separate specialised agents gained only conditionally, with parity or loss in most comparisons (Khatua et al. 2026).' -> fix 'At the same workload, two coding agents that split the work between them succeeded less often than one agent doing all of it, for every model tested (Khatua et al. 2026).' (arxiv:2601.13295; audit defect 2, major, Appendix D.2 repeat)

The other non-ok-looking manuscript entries in the audit (lines 770, 772, 827, 838, 842, 931) are `false_match`
author-name hits with no fix and need no action.
