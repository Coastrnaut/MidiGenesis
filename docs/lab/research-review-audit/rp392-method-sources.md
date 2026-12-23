# Method sources of the papers: registered and read? (RP-392, RP-735, RP-390)

Group R38, 2026-12-22, started 19:58 EST. Document and web work only; no product program ran. "The papers" are
`docs/lab/paper/manuscript.md` (ms) and `technical-report.md` (tr) at 4df3238a41. They share one reference list, ms:2338.
"The register" is `docs/lab/paper/sources.json` (693 works). Nothing in the papers or the register was edited.

## Question and rule, fixed before the web reading

1. Is every work in the reference list in the register, and does every citation in the text have an entry in the list?
2. Which methods do the papers use without a source, and does a source we can lawfully read support the sentence?
3. How can the register hold a method source that supports no claim?

A source "supports" a sentence only when a page or section that we opened says it. A search result, an index record or a
software manual is not a reading. A reading through a page-reading tool is marked "tool summary": a small model answered
questions about the full text, and nobody checked the wording by eye. Lawful copies are: open licence, the
publisher's own open page, the author's or institute's own page, or a work whose copyright has ended.

## Answer in short

- The list has 125 entries. 123 are in the register. **Hudak (2012) and Newcombe (1998) are not.**
- **Six works are cited in the text but have no entry in the reference list** (table 1). They are on the cited-only list.
- The papers name nine statistical methods without a source. An open source was read for seven of them, and each
  supports what the papers say the method is. For two (rank-biserial r, and McNemar's own 1947 paper) no page was read.
- Two sources add a caution that the papers do not state: the exact McNemar test is known to be too cautious, and
  bootstrap intervals over few groups tend to be too narrow.
- The register does not need a new kind of record. Its cited-only list can hold method sources with three more fields.

## Step 1: list against register

Two scripts, tried on made-up lines first (a planted missing work and a planted citation were both found):
`compare.py` matches by DOI, arXiv number, then title; `citations.py` looks for surname and year. They lie in
`C:/GIT/MidiGenesis-tmp/research-r/runs-38/`. Limit: a citation "Zhang et al. 2025b" matched a different Zhang 2025 entry and
was found by hand, so other hidden pairs of the same name and year are possible. Both scripts look at names, not at meaning.

**In the list, not in the register:** Hudak (ms:2392; cited at tr:279) and Newcombe (ms:2422; cited at ms:1425). The
release check knows Newcombe as an exception (`build_sources.py:706`). It cannot see Hudak: the entry has a web address only,
and the check looks for DOIs and arXiv numbers. The archived Hudak copy exists.

**In the list, cited nowhere by surname and year:** none is a fault. Pan and others is named as Logic-LM (tr:151) and
Allmendinger and others is split over a line end (tr:1128).

**Different ids for the same work, harmless:** ComposerX (list: Zenodo DOI; register: arXiv DOI) and PAL (register has no arXiv number).

### Table 1. Cited in the text, missing from the reference list

| Cited as | Where | Entry to add after ms:2338, in name order |
|---|---|---|
| Ferraz et al. 2024 | tr:1358 | Thomas Palmeira Ferraz, Kartik Mehta, Yu-Hsiang Lin, Haw-Shiuan Chang, Shereen Oraby, Sijia Liu, et al. (2024). LLM Self-Correction with DeCRIM: Decompose, Critique, and Refine for Enhanced Following of Instructions with Multiple Constraints. Findings of EMNLP 2024. doi:10.18653/v1/2024.findings-emnlp.458; arXiv:2410.06458. |
| Harikumar 2026 | tr:151 | Pranav Harikumar (2026). PlanCompiler: A Deterministic Compilation Architecture for Structured Multi-Step LLM Pipelines. **Preprint.** arXiv:2604.13092. |
| Pape et al. 2026 | tr:867 | David Pape, Jonathan Evertz and Lea Schönherr (2026). The Silent Hyperparameter: Quantifying the Impact of Inference Backends on LLM Reproducibility. **Preprint.** arXiv:2605.19537. |
| Row and Fazekas 2026 | tr:520 | Eleanor Row and György Fazekas (2026). A First Benchmark and Metric for Evaluating Polyphony in Symbolic Music using Voice Independence. ISMIR 2026. doi:10.5281/zenodo.25466276. |
| Zhang et al. 2025b | ms:1682, tr:1358 | Xianren Zhang, Xianfeng Tang, Hui Liu, Zongyu Wu, Qi He, Dongwon Lee, et al. (2025b). Divide-Verify-Refine: Can LLMs Self-Align with Complex Instructions? Findings of ACL 2025. doi:10.18653/v1/2025.findings-acl.709; arXiv:2410.12207. |
| Zhao et al. 2026 | tr:1455 | Xiangxin Zhao, Han Li, Shuaiting Li, Tianyi Zhao, Earl T. Barr, Federica Sarro, et al. (2026). Failure is a Process: The Anatomy of CLI Coding Agent Trajectories. **Preprint.** arXiv:2607.09510. |

The data come from `bibliography.bib`; they were not looked up again. The entry of Shaokun Zhang (ms:2469) and its citation at
tr:1455 then need "2025a".

## Step 2: method sources

### Table 2. Read, and what they say about our sentences

| Method, sentence | Source read | Supports? |
|---|---|---|
| Wilson intervals, ms:531, tr:701 | Wilson (1927), pp. 209-212, all four pages by eye. The formula is on pp. 209-210 | **Yes.** His formula gives our printed values: 24 of 24, 0.86-1.00; 6 of 24, 0.12-0.45; 21 of 44, 0.34-0.62 (tr:877, 883, 1020); 6 of 6, 0.61-1.00 (tr:1875) |
| Exact McNemar test, ms:530, ms:680, tr:700, tr:916 | Fagerland, Lydersen and Laake (2013), open licence (CC BY), full text, tool summary | **Yes, with a caution.** They credit McNemar with the large-sample test only, and describe the exact and mid-p forms on the pairs that differ. The formulas give our 7.6e-6 and 3.8e-6. They advise against the exact form in every case because it is too cautious, and recommend mid-p |
| Newcombe's method 10, ms:1425, tr:751, tr:917 | Newcombe (1998), read earlier (b11, pp. 2639, 2641-2642). Not opened again | **Yes.** The formula gives our 0.51-0.88 (tr:917) again. The copy lay on a course page of another university, so it is not a lawful copy to name or archive |
| Holm's correction, ms:530, tr:708 | Dey (2023), arXiv:2212.08372, pp. 5-6, by eye | **Yes.** Step-down rule with limits alpha/(n - i + 1); holds under any dependence between tests |
| Benjamini-Hochberg, ms:1212, ms:1413, tr:1599 | same, pp. 2 and 6, by eye | **Yes.** Step-up rule with limits i x alpha/n. It limits the share of false findings, and is proven for positive dependence, not for every kind. The C++ code does the same (`experiment_stats_adjust.cpp:88-104`) |
| Signed-rank test and Hodges-Lehmann shift, ms:529, ms:1265, tr:697 | Geyer, course page of the University of Minnesota (CC BY-SA), tool summary | **Yes, with a caution.** The shift is the median of all pairwise averages; the code does this (`experiment_stats_paired.cpp:400-408`). The test assumes that differences lie evenly around the middle. Zeros must not be dropped for the estimate |
| Bootstrap over briefs, ms:1426, tr:709, tr:1598 | Cameron, Gelbach and Miller (2006), working paper 06-21 of UC Davis, pp. 14-16, 19-21, 31, by eye | **Yes for the method, with a caution.** With 5 to 30 groups, common tests reject too often; percentile intervals cover less than bootstrap-t intervals (p. 16, reporting Sherman and le Cessie). It concerns regression, not our shifts |
| ICC(1), ms:1093, tr:1513 | Koo and Li (2016), PMC4913118, tool summary | **Yes.** One-way model when each item has its own set of measurements, as seeds inside a brief. They ask for the model and the interval, and both are given |
| Kappa 0.34 "only weakly beyond chance", ms:1783; kappa 0.44 "agreed only moderately", tr:1455 | McHugh (2012), open licence (CC BY-NC), PMC3900052, tool summary | **Yes for the first.** 0.34 is "fair" on Cohen's scale and "minimal" on hers. 0.44 is "moderate" on Cohen's scale but "weak" on hers, so tr:1455 depends on the scale used |
| Plan fixed before the runs, no registry, ms:468-471 | Nosek and others (2018), PMC5856500, tool summary | **Yes.** They ask for an independent registry. The paper says that it has none and that "preregistered" means only "fixed in that plan" |
| "Exploratory" labels, ms:112-122 | Gelman and Loken (2013), author's page, pp. 11, 13-14, by eye | **Yes.** Choices that depend on the data make p values hard to read; they suggest an exploratory study first, then a fixed second one. This is a source for "forking paths" |
| ITT, failed cells count as not adherent, tr:50, ms:885 | Hollis and Campbell (1999), PMC28218, tool summary | **Partly.** It defines ITT for patients in trials and asks for a clear account of missing answers. Counting a failed model call as a failure is our own rule by analogy |
| Refused or cut calls are kept, never sent again, ms:597 | Dekoninck and others (2026), "The Hidden Effect of Retrying Requests in LLM Evaluation", MathArena web page, tool summary | **Yes, as a reason.** Sending failed requests again can raise a measured score by up to about 5%, and hides cost. A web page, not peer reviewed |

### Table 3. No page read

| Source | Why |
|---|---|
| McNemar (1947), doi:10.1007/BF02295996 | No open copy found. Cambridge asks for payment and the Springer page redirects to a login. Only the abstract was read: two formulas, and the link to chi-square |
| Holm (1979), doi:10.2307/4615733 | JSTOR. The only free file is on a course list, origin unknown; not opened |
| Benjamini and Hochberg (1995) | Oxford: PDF for subscribers only. The page confirms the claim for independent tests |
| Wilcoxon (1945), doi:10.2307/3001968 | JSTOR; no open copy looked for beyond one index query |
| Hodges and Lehmann (1963), doi:10.1214/aoms/1177704172 | Project Euclid returned an empty page to the reader, in three tries. A person can probably open it |
| Brown, Cai and DasGupta (2001) | Same, two tries |
| Kerby (2014), rank-biserial r | The publisher refuses automated requests. A search result says CC BY-NC-ND. **So rank-biserial r has no read source.** The code uses (W+ - W-)/(W+ + W-) (`exp/stats.py:64`) |
| Altman and Bland (1995) | The open PMC page is a scan; its text did not come through |
| NIST AI 800-3 | Open and searched word by word: p. 37 treats missing trials, but gives no rule for refused calls |

**Own rules, no source needed or found:** the minimum of 12 groups for a cluster bootstrap (ms:1975) comes from the project's own
validation step, not from Cameron and others, who give no such number in the pages read. How refused paid calls count is our own rule.
