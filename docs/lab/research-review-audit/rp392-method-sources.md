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
- The papers use ten statistical methods without naming a source: Wilson, McNemar, Holm, Benjamini-Hochberg, signed-rank,
  Hodges-Lehmann, bootstrap over briefs, ICC, kappa and rank-biserial r. An open source was read for nine, and each supports what
  the papers say the method is. Rank-biserial r has none. McNemar's own paper has no open copy; a later open paper covers the test.
- Two sources add a caution that the papers do not state: the exact McNemar test is known to be too cautious, and
  bootstrap intervals over few groups can be too narrow.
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
| Exact McNemar test, ms:530, ms:680, tr:700, tr:916 | Fagerland, Lydersen and Laake (2013), open licence (CC BY), full text, tool summary | **Yes, with a caution.** They credit McNemar with the large-sample test only, and describe the exact and mid-p forms on the pairs that differ. The formulas give our 7.6e-6 and 3.8e-6. They advise against the exact form in every case because it is too cautious, and recommend mid-p. An earlier reading of the abstract (b120) says the same |
| Newcombe's method 10, ms:1425, tr:751, tr:917 | Newcombe (1998), read earlier (b11, pp. 2639, 2641-2642). Not opened again | **Yes.** The formula gives our 0.51-0.88 (tr:917) again. The copy lay on a course page of another university, so it is not a lawful copy to name or archive |
| Holm's correction, ms:530, tr:708 | Dey (2023), arXiv:2212.08372, pp. 5-6, by eye | **Yes.** Step-down rule with limits alpha/(n - i + 1); holds under any dependence between tests |
| Benjamini-Hochberg, ms:1212, ms:1413, tr:1599 | same, pp. 2 and 6, by eye | **Yes.** Step-up rule with limits i x alpha/n. It limits the share of false findings, and is proven for positive dependence, not for every kind. The C++ code does the same (`experiment_stats_adjust.cpp:88-104`) |
| Signed-rank test and Hodges-Lehmann shift, ms:529, ms:1265, tr:697 | Geyer, course page of the University of Minnesota (CC BY-SA), tool summary | **Yes, with a caution.** The shift is the median of all pairwise averages; the code does this (`experiment_stats_paired.cpp:400-408`). The test assumes that differences lie evenly around the middle. Zero differences need special treatment in the test only, not in the estimate |
| Bootstrap over briefs, ms:1426, tr:709, tr:1598 | Cameron, Gelbach and Miller (2006), working paper 06-21 of UC Davis, abstract and pp. 15-16, 20-21, 31, by eye, not the whole paper | **Yes for the method, with a caution.** With 5 to 30 groups, common tests reject too often; percentile intervals cover less than bootstrap-t intervals (p. 16, reporting Sherman and le Cessie). It concerns regression, not our shifts |
| ICC(1), ms:1093, tr:1513 | Koo and Li (2016), PMC4913118, tool summary | **Yes.** One-way model when each item has its own set of measurements, as seeds inside a brief. They ask for the model and the interval, and both are given |
| Kappa 0.34 "only weakly beyond chance", ms:1783; kappa 0.44 "agreed only moderately", tr:1455 | McHugh (2012), open licence (CC BY-NC), PMC3900052, tool summary | **Yes for the first.** 0.34 is "fair" on Cohen's scale and "minimal" on hers. 0.44 is "moderate" on Cohen's scale but "weak" on hers, so tr:1455 depends on the scale used |
| Plan fixed before the runs, no registry, ms:468-471 | Nosek and others (2018), PMC5856500, tool summary | **Yes.** They ask for an independent registry. The paper says that it has none and that "preregistered" means only "fixed in that plan" |
| "Exploratory" labels, ms:112-122 | Gelman and Loken (2013), author's page, pp. 11, 13-14, by eye | **Yes.** Choices that depend on the data make p values hard to read; they suggest an exploratory study first, then a fixed second one. This is a source for "forking paths" |
| ITT, failed cells count as not adherent, tr:50, ms:885 | Hollis and Campbell (1999), PMC28218, tool summary | **Partly.** It defines ITT for patients in trials and asks for a clear account of missing answers. Counting a failed model call as a failure is our own rule by analogy |
| Refused or cut calls are kept, never sent again, ms:547 | Dekoninck and others (2026), "The Hidden Effect of Retrying Requests in LLM Evaluation", MathArena web page, tool summary | **Yes, as a reason.** Sending failed requests again can raise a measured score by up to about 5%, and hides cost. A web page, not peer reviewed |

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

**Not looked for:** sources for Spearman's and Kendall's rank correlation, the Dirichlet weights and the permutation range (tr:706-707,
ms:766). They are textbook methods. No sentence depends on a finer point of them.

## Step 3: sentences where the source adds something

| Where | Old text | Proposed text |
|---|---|---|
| ms:530 | single constraints use exact McNemar, | single constraints use the exact McNemar test, which is known to be cautious (Fagerland et al. 2013), |
| ms:1426 | but their coverage was not checked. | but their coverage was not checked. With few groups, percentile intervals can be too narrow (Cameron et al. 2006, on regression). |
| tr:699 | the matched-pairs rank-biserial r. | the matched-pairs rank-biserial r, (W+ - W-)/(W+ + W-). |
| ms:1265, ms:1272, ms:1284 | had no difference and were dropped by the test | had no difference; the test drops them, the shift keeps them |
| ms:531 | Wilson intervals are given only | Wilson intervals (Wilson 1927) are given only |
| tr:1455 | agreed only moderately on the type of cause (kappa 0.44 | agreed only moderately on the type of cause (kappa 0.44, "moderate" on Cohen's scale |

The fourth row rests on the code: `hodgesLehmann` hands every finite difference, zeros included, to `walshMedian`
(`experiment_stats_paired.cpp:415-420`). That is the code of this branch; the frozen build was not opened. No printed number changes in any row.
References for the new citations: Morten W. Fagerland, Stian Lydersen and Petter Laake (2013), The McNemar test for binary matched-pairs data: mid-p and
asymptotic are better than exact conditional, BMC Medical Research Methodology 13:91, doi:10.1186/1471-2288-13-91. A. Colin
Cameron, Douglas Miller and Jonah B. Gelbach (2006), Bootstrap-Based Improvements for Inference with Clustered Errors, UC Davis working paper 06-21.
Edwin B. Wilson (1927), Probable Inference, the Law of Succession, and Statistical Inference, Journal of the American Statistical
Association 22(158):209-212, doi:10.1080/01621459.1927.10502953.

## Step 4: how the register can hold method sources

`sources.json` is built from claim links, so a method source does not belong there. `CITED_ONLY` in
`tools/build_sources.py:711` already lists works that a paper cites but no claim counts, and `SOURCES.md` prints it. Proposal:

1. Add three fields to each row: `kind` ("method", "related work" or "finding"), `read` (pages or sections, and by whom),
   `sentence` (paper and the words the source supports). The nine rows of today get `kind` "finding" or "related work".
2. Allow an id that starts with `url:`, and allow `file` to be empty when `no_copy` gives the reason. Today every row needs a hash.
3. Move Newcombe from `CITED_OUTSIDE_REGISTER` (line 706) to this list, so that the exception holds only a version note.
4. A new check: every row whose paper is `manuscript.md` or `technical-report.md` must have an entry under "## References". It would
   have found all six works of table 1. It must also list references that have neither a DOI nor an arXiv number.
5. Only works that a paper cites go in. A source used for a study design stays in `doc3-method-sources.tsv`.

### Rows (for the two works already cited, and for three more if step 3 is taken)

| key | id | kind | file | sha256 | no_copy | read | cited_as |
|---|---|---|---|---|---|---|---|
| Hudak2012haskell | url:cs.yale.edu/homes/hudak/Papers/HSoM.pdf | related work | book_hudak2012-hsom-draft.pdf | 8852c76d227ed2d44edb4273d52f592f2955b985fa86ad93d81466dc65f82a19 | | see review-round11-C03.json | Hudak 2012 (tr) |
| Newcombe1998improved | doi:10.1002/(sici)1097-0258(19981130)17:22<2635::aid-sim954>3.0.co;2-c | method | | | copy read is on a course page; no licence | pp. 2639, 2641-2642 (b11) | Newcombe 1998 (ms) |
| Wilson1927probable | doi:10.1080/01621459.1927.10502953 | method | | | scan carries JSTOR terms | pp. 209-212 | Wilson 1927 (ms) |
| Fagerland2013mcnemar | doi:10.1186/1471-2288-13-91 | method | | | to be archived first (CC BY) | full text, tool summary | Fagerland et al. 2013 (ms) |
| Cameron2006bootstrap | url:repec.dss.ucdavis.edu, paper 06-21 | method | | | no licence stated | abstract, pp. 15-16, 20-21, 31 | Cameron et al. 2006 (ms) |

All five also need a record in `bibliography.bib`; none has one.

## Step 5: unread works of RP-390, lawful copies sought

Nine works of the table in `search-design.md` were tried, each with one search and at most three page requests. The other works in that table were not tried again.

| Work | Result |
|---|---|
| C02, What constitutes a musical pattern? (Melkonian and others 2019) | **Open copy found and results read** (author's page at Utrecht University, pp. 101-102). In patterns marked by experts, exact repetition is the largest group in both data sets, then transposition; patterns found by programs are more mixed and often fit no rule. The paper gives charts, not numbers, in these pages. It fits what C02-R2 already concedes, that automatic motif measures agree poorly with people. **No change to R2.** R4 was not judged |
| C04, Palantir (Sarma and others 2012) | An open copy is offered by the University of Nebraska repository (digitalcommons.unl.edu/csearticles/104). The file refused the reader; a person can open it. **Abstract only:** in two laboratory experiments, users warned early found and solved more conflicts. That favours warnings and does not weigh against C04-R4, but the numbers are unread |
| C07, Ad Hoc Transactions through the Looking Glass (2024) | A copy on the authors' group page (ipads.se.sjtu.edu.cn) appeared in a search; the site did not answer. Still unread |
| C13, a MIR system is a "horse" (Sturm 2014) | An index names HAL record hal-01635373; HAL blocked the reader. Still unread |
| C19, Uncertainty and Surprise (Cheung and others 2019) | Queen Mary repository has a record; the page came back empty. Still unread |
| C14, Das and Dennis (1997); C09, Verdant | No lawful copy found |
| C09, Variolite | Only on a site that is not the authors' or the publisher's; not opened |
| C06, Autoregressive Self-Evaluation | The search did not find the work at all |

So the opposing case is still narrowed by access for these claims. `search-design.md` can change "A" to "open copy, read in part" for
Melkonian and "open copy, blocked for programs" for Palantir. The HCI and version-control texts of finding i21601 were not tried.

## Reading of the three items

- **RP-392:** nearly done. Left: apply table 1, choose the rows of step 3, extend the list (step 4), and compare SeraEdit and M6(GPT)3 with the
  versions of record, which the publisher pages have refused before. A source for exploratory reporting (Nosek; Gelman and Loken) and
  one for refused calls (Dekoninck, a web page) are now found.
- **RP-735:** the comparison of list and register is done here, by script. Left: a tool for file:line statements, licence and origin notes.
- **RP-390:** open. One work read in part, one located.

## Not checked

The third paper, `mgchart-manuscript.md`, and its own list. Wording of tool summaries by eye. Whether each of the other 121 list entries
supports its sentence (other groups did that). Titles and authors of table 1 against the publishers. Two index queries were refused (429)
and not repeated. Copies fetched by the page reader stayed in the session's own folder and were not put in the repository.

## What was left, 2026-12-23

Group R56, started 01:30 EST. Documents only: no web, no product program, no test. Read at 10dd006da9. The papers, the register and
the tools were not edited; every text below is a proposal. The six works of table 1, and Fagerland and two more, are in the list now.

### Step 3 again: what today's sentences still need

| Row of step 3 | Today | Verdict |
|---|---|---|
| Exact McNemar is cautious | ms:530 says "known to be conservative (Fagerland et al. 2013)"; entry at ms:2369 | Already there |
| Percentile intervals, few groups | ms:1423 still ends "but their coverage was not checked." | **Still useful**, text below |
| Rank-biserial formula | tr:702 | Already there |
| Test drops zeros, shift keeps them | ms:1262, 1269, 1281 | Already there, all three |
| "(Wilson 1927)" | ms:531, no citation | Not needed: the name says which formula, and the printed values follow from it. It could be added with the list change below, because no copy may be archived |
| Kappa 0.44 on Cohen's scale | tr:1455 | Already there |

**Proposed, ms:1423.** Old: "Bootstrap intervals of shifts, medians, AUC and ICC use the same code as those of means, but their coverage was not checked."
New: "Bootstrap intervals of shifts, medians, AUC and ICC use the same code as those of means, but their coverage was not checked. With few
briefs such percentile intervals can be too narrow (Cameron et al. 2006, a study of regression with 5 to 30 groups)."
The same sentence without the source is at tr:1597-1598; one place is enough. New entry, before Cancino-Chacón (ms:2355): "A. Colin Cameron, Jonah B. Gelbach
and Douglas L. Miller (2006). Bootstrap-Based Improvements for Inference with Clustered Errors. Working paper 06-21, Department of Economics, University of
California, Davis." The order of the names differs between step 2 and step 3 above; check it on the title page before use.

Sources of table 2 with no row in step 3 (Holm and Benjamini-Hochberg through Dey, Koo and Li, McHugh, Nosek, Gelman and Loken, Hollis and Campbell,
Dekoninck): no sentence of today's papers says more than "this method was used" or "this is our rule", so none needs a citation.

### SeraEdit and M6(GPT)3 against the texts we hold

Held: the author's R1 manuscript of SeraEdit and its detection report (deposit 23117392), read here whole apart from its reference list; and the
arXiv v3 text of M6(GPT)3, read here in Sections 3.1 and 7, in the conclusions, and by word search elsewhere. **The published versions are not held,
so the comparison with them stays open.** SeraEdit's source code was not opened.

Agree with the texts, all numbers included: SeraEdit's 180 of 180 invalid patches after one detector fix, 9 fault families, 20 scores, 20 of 20 stale and
20 of 20 protected, 3 of 20 valid controls, 0 of 73 scores changed outside the target, 34 of 110 refused (tr:205-209, tr:1894-1895, ms:234);
fingerprint, scopes, rollback, undo by revision and user review (tr:200-204); the plan only mentioned (tr:138). M6(GPT)3's template fields, revision
by the user, 23 listeners, five best pieces of each system, hand-picked, no significance test, no seed named (ms:199-201, ms:229, tr:107-113, tr:233).

Four places can be more exact. None is a wrong number.

| Where | Today | What the text says | Proposed |
|---|---|---|---|
| tr:208-209 | None of 73 scores changed outside the target, but 34 of 110 tasks were refused | The main result is missing: strict success was 63 of 110 for the full pipeline, 65 for patches alone, 72 for rewriting the whole score (Section 3.1) | After "erroneously refused 34 of 110 executable tasks." add: "It completed 63 of 110 tasks, against 72 when the model rewrote the whole score, and the author claims no gain in editing success." |
| tr:206, tr:1895 | "But 3 of 20 valid controls were also rejected."; "false refusals: ... 3 of 20 valid controls" | The author says this is a limit of the MusicXML export (grace-note dynamics change), not false alarms of the checker alone (Section 3.2). `mgchart-manuscript.md:1186` already says so | tr:206: "But 3 of 20 valid controls were also rejected, because grace-note dynamics changed in the MusicXML round trip." tr:1895: "and 3 of 20 valid controls, the latter from an export limit" |
| ms:234, tr:310 | "LLM path not replayed" | Saved model answers were run again with repair switched off (62 of 120 correct, against 73), and all 360 metric rows were computed again with the same result. No test asks whether the model path repeats exactly | "no repeat test of the LLM path" |
| tr:233 | "(23 listeners comparing it with ComposerX and another model)" | A second part asked how well five generated songs fit their descriptions: 3.80 of 5 overall, against 4.06 for the real songs (Table 6). This is close to what we call adherence | "(23 listeners comparing it with ComposerX and another model, and rating how well five songs fit their descriptions)" |

Also for M6(GPT)3: the printed average scores are 3.29, 3.20 (MMT) and 2.97 (ComposerX), each with a 95% interval of about 0.09 to 0.10 either way. The lead over MMT
is inside the intervals; "no significance test" is right, and intervals are given. The row order was worked out from the averages, because the
extracted text mixes the lines. "Released" at ms:229 rests on the authors' statement and on the
code repository seen earlier (`novelty-matrix.md:199`, no licence file); the only address in the text is a demo page.
The published paper has 6 pages and arXiv v3 has 9, so the two may differ in what they report.

### Step 4: is the change to the cited-only list made?

**No.** `CITED_ONLY` (`tools/build_sources.py:711`) has 11 rows now and none has `kind`, `read` or `sentence`. `sources.json` has no such fields, and needs none.
Newcombe is still an exception (line 706), and Hudak is still seen by no check. Nothing checks that a cited-only work is in the reference list.
The proposal, as text to paste:

1. In every row of `CITED_ONLY`: `"kind": ..., "read": ..., "sentence": ...`, from the table below.
2. In `cited_only_problems`, inside the loop and in place of its last test (the one on `hashes`):

```python
        if entry.get("kind") not in ("method", "related work", "finding"):
            problems.append(f"{name}: kind is not method, related work or finding")
        if not entry.get("read"):
            problems.append(f"{name}: does not say what was read")
        if not entry.get("sentence") or entry["sentence"] not in " ".join(papers[entry["paper"]].split()):
            problems.append(f"{name}: {entry['paper']} does not hold the words it supports")
        if not entry["file"] and not entry.get("no_copy"):
            problems.append(f"{name}: no archived copy and no reason")
        if entry["file"] and hashes is not None and hashes.get(entry["file"]) != entry["sha256"]:
            problems.append(f"{name}: cached copy {entry['file']} is missing or has other bytes than recorded")
        # The two papers share the list in manuscript.md; mgchart-manuscript.md has none yet.
        is_listed = {entry["id"], entry.get("also")} & in_list or (entry["id"].startswith("url:") and entry["id"][4:] in listed)
        if entry["paper"] != "mgchart-manuscript.md" and not is_listed:
            problems.append(f"{name}: not under ## References of manuscript.md")
```

3. Before that loop:

```python
    listed = papers["manuscript.md"].partition("\n## References\n")[2].partition("\n## ")[0]
    in_list = {f"{kind}:{value}" for kind, value in cited_ids(listed)}
```

4. In `check_release`: a work without DOI and arXiv number gets the id `"url:" + url` without `https://www.` in `bib_ids`; `paths` leaves out rows with an
   empty `file`. In the page builder (line 1296) two more columns, "Kind" and "Read".

5. The planted cases in `tools/test_integrate_redteam.py:53-58` must get the three fields and a `manuscript.md` text with the reference in it, or they fail.

The code above was put into a copy of the tool in memory and run; no file of the tool was changed. With the fields filled as below, 0 faults in 11 rows, so all 9 rows of the two papers are in the
reference list; with today's rows, 33 (three missing fields each). Five planted faults were each found: an entry without its arXiv number, a wrong sentence, a
row with neither copy nor reason, a wrong hash, and empty fields. A `url:` row for Hudak with a reason passes. The full release check was not run.

| Key | kind | sentence (words in the paper today) | read |
|---|---|---|---|
| Li2024music | related work | poses over 14,000 music questions to 16 models | open |
| Zhang2023loop | related work | has a language model pick specialised models | full text, v2 (`agents-1210b/b3-literature-tool-use-music.md:37`) |
| Zhao2026failure | finding | 28% of 1,184 failed runs showed no visible failure signal | open |
| Ferraz2024decrim | finding | resampling beat revision when the feedback was strong | open |
| Harikumar2026plancompiler | finding | 278 of 300 data tasks succeeded | open |
| Pape2026silent | finding | scored up to 16.6 points apart under different serving programs | open |
| Row2026first | finding | correlation 0.70, five excerpts | open |
| Zhang2025divide | finding | did better than resampling | open |
| Fagerland2013mcnemar | method | which is known to be conservative | full text, tool summary (step 2) |
| Yuan2025structured | finding | the effect was small for GPT-4o in most settings | open |
| Kanishka2026structure | finding | when the reasoning field came before the answer | Table 1, p. 4624 (`lit-continuation-and-encoding.md:46`) |

"Open" means that this group did not look for the reading record; it must be filled from the claim or review files, not guessed.
Reference entries with neither a DOI nor an arXiv number are five: Anders 2007, Bernstein and others 1987, Gray and others 1976, Hudak 2012 and Pillai and others 2014. By the
comparison above, only Hudak is missing from the register.

### Same surname, same year: can the citations be told apart?

Two scripts, kept in `C:/GIT/MidiGenesis-tmp/research-r/runs-56/`: `pairs.py` lists entries with the same first surname and year; `cites.py` reads every citation of the form "Name, co-authors or
et al., year, letter" and names each entry that fits. Tried first on made-up papers: "Smith et al. 2024" with two such works was called unclear, also over a line end;
"2024b", "Smith and Lee 2024" and "Smith, Jones and Wu 2024a" were not; a citation with no entry was reported.

**Manuscript and technical report: none is unclear.** 134 entries, 307 places read. Three names occur twice in one year, each with letters in list and text: Gao 2023a
(reward models) and b (PAL), Yang 2026a (roles) and b (work reports), Zhang 2025a (which agent failed) and b (Divide-Verify-Refine). All their
citations carry the letter, and by the sentence around it each has the right one (ms:963, 1622, 1682; tr:151, 171, 185, 622, 1358, 1377, 1455, 2361). 52 places fitted no entry. They were read
one by one: dates, venues, product names and codes, two works that ms says are left out on purpose (tr:2370), and three that the script misread (Hajič "jr.", a name over a line end, "LLM-42, Gond").

**MGChart paper: one citation cannot be told apart from the shared list.** It has no reference list yet, only comments with keys. "Gao et al. 2023" (mg:68 and mg:1158) fits both
Gao entries of the shared list; its comments name `Gao2023scaling`. Proposed at both places: "Gao, Schulman and Hilton 2023a", as in the other papers.
Three more names fit two works of `bibliography.bib`, but only one that the papers cite, so they need care only if the other is ever cited: Kim and others 2026 (Decomposer is meant), Wang and others
2025 (NotaGen), Wu and others 2022 (AI Chains).

Limits: the scripts see "Name year" forms only, not a work named without its year or a citation such as "[Name2025key]"; the appendix lists of the technical report (from tr:2631) were not
compared; a citation that names the wrong work but has a unique name and year is not found.

### Still open

SeraEdit and M6(GPT)3 against the published versions; a read source for rank-biserial r; the reading record of eight cited-only works; everything proposed here waits for whoever edits the papers and the tool.

### Applied (research lead, 2026-12-23, 01:37 EST)

Each number was read again in the texts we hold (SeraEdit R1 manuscript lines 19-25, 264-268 and 300; its detection report line 28; M6(GPT)3 v3, Section 7
and Table 6). Applied: all rows of "SeraEdit and M6(GPT)3" in both papers, and "Gao, Schulman and Hilton 2023a" in the MGChart paper. Not applied yet: the sentence with
Cameron and others 2006 (its title page and its list record come first) and the change to the cited-only list.

## What was still open, 2026-12-23

Group R61, started 02:08 EST. Public web pages and open indexes only; no product program, build or test. Read at 73ae8a041d. The papers, the register and
the tools were not edited: every text below is a proposal. Copies fetched for reading stayed in the session's own folder.

| Question | Answer |
|---|---|
| A readable source for rank-biserial r | **Found:** Fiel Peres (2026), open licence, p. 7. Its size and its sign rule are the ones we use, if its N counts the pairs that differ |
| Cameron, Gelbach and Miller | t0344 is from **2007**, not 2006. The journal version is from **2008**, not 2011. The sentence proposed above ("Step 3 again") joins two facts that do not belong together; new text below |
| SeraEdit | Published, open access. The journal page refused the reader. **The published abstract holds the main numbers we print, all equal.** The rest stays unchecked |
| M6(GPT)3 | Published by IEEE. The page came back empty. The published abstract equals that of arXiv v3 but holds none of the numbers we print. **Open** |
| Licence notes (RP-735) | See "Licence and origin notes" below |

### Rank-biserial r

Ours: (W+ - W-)/(W+ + W-), pairs without a difference dropped first, so it is above 0 when the first arm is higher (`docs/lab/paper/exp/stats.py:52`; tr:702; ms:529 gives the name only).

**Source read by eye:** Fernanda Fiel Peres (2026). Effect sizes for nonparametric tests. Biochemia Medica 36(1):010101. doi:10.11613/BM.2026.010101, pp. 4 (Table 2) and 7;
https://pmc.ncbi.nlm.nih.gov/articles/PMC12701665/. Licence CC BY 4.0, printed on its first page, so it may be archived.

- Formula 11 (p. 7): rc = 4 |T - (R+ + R-)/2| / (N (N + 1)), with R+ and R- the sums of the positive and negative ranks, T the smaller of them and N the number of pairs.
- Sign (p. 7): 1 when all differences are positive (second group higher), -1 when all are negative. The author names Kerby (2014) for this.

**Checked by a small script** on 2,000 made-up sets with ties and zeros, against our own function:

- With N as the number of pairs that differ, formula 11 gives the size of our r in 2,000 of 2,000 sets.
- With N as all pairs, it differs in 1,320 of them. Our phrase development case (19 falls, 5 unchanged; tr:1067) would then be about 0.63 in size, not 1.00. The article does not say which N is meant
  when some pairs are equal; for the test's z value it counts "non-zero differences" (p. 6).
- The article's own example (T = 21, N = 10) gives 0.236, as printed.
- Formula 11 has absolute bars, so it cannot be negative, although the text gives a range from -1. For the sign we rest on its text, not on its formula.
- Two sets with a known answer (all higher, all lower) gave 1 and -1.

So the source supports the name, the size and the direction. It does not support dropping equal pairs: that is our rule, and tr:700-701 and tr:1067 state it.

**Proposed, tr:702.** Old: "the matched-pairs rank-biserial r, (W+ - W-)/(W+ + W-)." New: "the matched-pairs rank-biserial r, (W+ - W-)/(W+ + W-), over the pairs that differ (Fiel Peres 2026)."
New entry, after Ferraz (ms:2372): "Fernanda Fiel Peres (2026). Effect sizes for nonparametric tests. Biochemia Medica 36(1):010101. doi:10.11613/BM.2026.010101."

Others tried:

| Work | Result |
|---|---|
| Kerby (2014), doi:10.2466/11.IT.3.1 | An index gives CC BY-NC-ND and a free PDF at the publisher, but the publisher refuses the reader (403). Not reachable for a program; a person can probably open it. A copy on Scribd was not opened |
| Cureton (1956), doi:10.1007/BF02289138 | Closed. Not read |
| Wendt (1972) | Not looked for, because a source was found |
| van Doorn and others, arXiv:1712.06941 (preprint), pp. 14-15 | Read, **not usable**: it defines W with signs (W = 3 in its example), then uses 1 - 4W/(n(n+1)), which gives 0 there, and then counts pairs without ranks, which gives 1/3. Our formula gives 0.5. The journal version was not looked at |
| Tomczak and Tomczak (2014) | Free to read, all rights reserved; not opened |
| Manual of the R package effectsize | Same definition as ours, equal pairs dropped by default. A manual is not a reading by the rule of this page |

### Cameron, Gelbach and Miller

| Version | Record |
|---|---|
| UC Davis working paper 06-21 | July 14, 2006 on the cover, June 14, 2006 on the title page. **This is the text we read.** The cover names Cameron, Miller, Gelbach; the title page of the paper itself names Cameron, Gelbach, Miller. That explains the two orders in this page |
| NBER technical working paper t0344, doi:10.3386/t0344 | September 2007 (Crossref). Cameron, Gelbach, Miller. The NBER site refused the reader (403) |
| **Journal version**, doi:10.1162/rest.90.3.414 | Bootstrap-Based Improvements for Inference with Clustered Errors. Review of Economics and Statistics 90(3):414-427, August 2008 (Crossref). Cameron, Gelbach, Miller. Not read |
| The 2011 paper | A **different** work by the same three: Robust Inference With Multiway Clustering, Journal of Business & Economic Statistics 29(2):238-249, doi:10.1198/jbes.2010.07136 (NBER t0327 of 2006). It is not what ms:1423 needs |

What the text says, by eye, p. 16 of 06-21: simulations of Sherman and le Cessie (1997) for ordinary regression, with as few as ten groups, found for 90% intervals that bootstrap-t falls short
by much less than the percentile method. The same sentence says that the percentile method did better than the usual robust intervals. The range "5 to 30 groups" belongs to the authors' own simulations (p. 19), and
the 13 methods in those do not include the percentile method. So "too narrow (Cameron et al. 2006, a study of regression with 5 to 30 groups)" is not exact.

**Proposed, ms:1423,** after "but their coverage was not checked.": "With few briefs, percentile intervals can cover less often than they state; this was seen in simulations of regression with as few as ten groups
(Sherman and le Cessie 1997, as reported by Cameron et al. 2008)."
**Entry,** before Cancino-Chacón: "A. Colin Cameron, Jonah B. Gelbach and Douglas L. Miller (2008). Bootstrap-Based Improvements for Inference with Clustered Errors. Review of Economics and Statistics 90(3):414-427.
doi:10.1162/rest.90.3.414. Read as UC Davis working paper 06-21 (2006), p. 16; the journal text was not read."
This replaces the sentence and the entry proposed in "Step 3 again" and the row Cameron2006bootstrap in step 4.

### SeraEdit and M6(GPT)3: the published versions

**SeraEdit.** SoftwareX 36, 103158, registered October 28, 2026, licence CC BY 4.0 for the published version (Crossref). ScienceDirect and the directory DOAJ refused the reader (403); the publisher's text service
answered 429 and was not asked again. A person can probably open the article for free: https://doi.org/10.1016/j.softx.2026.103158.
The published abstract is in OpenAlex. Its 152 words equal those of the R1 manuscript (compared by script; letter case and punctuation aside), as tr:66 says. It holds these numbers of ours:

| Number in our papers | Published abstract |
|---|---|
| 180 of 180 invalid patches refused, after one detector fix (tr:205-206, ms:234) | same |
| 3 of 20 valid controls refused, by the round trip (tr:206-207, tr:1895) | same |
| 0 of 73 output scores changed outside the target (tr:208) | same |
| 34 executable tasks refused (tr:209, tr:1895) | same |
| 63 of 110 against 72 of 110 tasks completed, no gain claimed (tr:209) | same |

Not in the abstract, so from the R1 manuscript and its deposit only: 9 fault families, 20 scores, 20 of 20 stale and 20 of 20 protected patches (tr:205-206).
tr:209-210 says that "these numbers are from the R1 manuscript and have not been checked against the version of record", and tr:1895 "(not checked against the version of record)". For the five rows above that is now too strict.

- **Proposed, tr:209-210:** "The numbers for all invalid patches, valid controls, changed scores, refused tasks and completed tasks are also in the published abstract. The fault families and the stale and protected cases are from the
  R1 manuscript and have not been checked against the published article."
- **Proposed, tr:1895:** "(both numbers are also in the published abstract)" in place of "(not checked against the version of record)".
- tr:66 "which we could not reach" is still true for our programs. The article is open access, so it can be read and archived once a person fetches it.

**M6(GPT)3.** ICMEW 2025, pp. 1-6, doi:10.1109/ICMEW68306.2025.11152218. OpenAlex lists no free copy of that version. The arXiv page says "Published in 2025 IEEE ... (ICMEW)";
v3, the text we hold, is from September 28, 2025. The published abstract (OpenAlex) equals that of v3, 165 words. It has no numbers, so the 23 listeners, the five best pieces
and the average scores stay unchecked against the published paper. "Released" (ms:229) has a public page: https://github.com/jpocwiar/M6-GPT3-Composer-Demo holds a notebook and two code folders and shows no licence file (seen 2026-12-23, page-reading tool).

### Licence and origin notes (RP-735)

The item says: treat licence labels as claims that nobody has checked, and keep a record of where each came from. State before this group: 362 of the 693 works in `sources.json` had a label, copied in
most cases from the OpenAlex index; 331 had "unknown" or none. `SOURCES.md` does not say that the labels are unchecked.

**Works without a label: 331 looked up, 319 now have a statement.** The table is `rp735-licences-2026-12-23.tsv` in this folder: one row per work, with the statement, its address and the date.
arXiv's own record service was asked for 227 works; DataCite was asked for the same works and agreed on 226 (for the other, cs/0701157, arXiv states nothing and DataCite says "assumed"). Nine more works are held
as arXiv files although the register gives no arXiv number, and were read from DataCite. The other statements come from publisher or repository pages, from Crossref, or from a line in the copy we hold.
Eight rows drawn at random were compared with the licence link on the arXiv page itself: all equal. An invented arXiv number gave an error, as it should.

| Statement found | Works |
|---|---|
| Open licence on the arXiv copy (Creative Commons, or public domain by CC0) | 95 |
| Open licence on the published or repository copy only | 30 |
| arXiv's own licence: arXiv may distribute it, no permission for others | 137 |
| Publisher's own terms, no open licence recorded | 31 |
| Other statement without an open licence (all rights reserved 3; research copies only 8; free to read, no licence named 5; "non-commercial" label at Zenodo 5; five single cases) | 26 |
| No statement found | 12 |

Open means only that somebody may pass the text on. For our use (reading, short facts, citation) nothing changes. The arXiv licence belongs to the newest version and to the arXiv copy, not to the journal text; 124 of the 227 have more
than one version, and the licence of the version we read was not looked up apart. "Publisher's own terms" means that Crossref names such terms and no open licence; the terms were not read.

**The 12 without a statement:** Cassandra (ICSE 2013), two Computer Music Journal papers (comj_a_00147, comj_a_00359), Fischer and others 2021 (Music Perception), IJCAI 2023/640, Bernstein and others 1987, lottery scheduling 1994, the thesis of
Anders 2007, Gray and others 1976, Gray 1981, the MEC 2019 abstract, and CDE (USENIX ATC 2011). The text of each copy we hold was searched for a licence line, with no hit. No guess was entered.

**Works with a label: is it right?** All 241 labelled works that have an arXiv number were compared with what arXiv states. 183 agree. In 10 the label says only "other-oa". In 48 the label differs; for 41 of these the copy we hold is
the arXiv file, so the label describes another copy or is wrong. In 27 of the 41 the label is an open licence while arXiv states only its own non-exclusive one. 10 of the 41 are registered under their arXiv number alone, so there no
other copy explains the difference inside the register. The other 7 hold a published copy, and the label may be right for it. All 58 rows are in `rp735-licence-labels-2026-12-23.tsv`. The 121 labelled works without an arXiv number were not checked.

**Data files.** The data sets behind the CHART statistics have notes, in `source-register.md` (S1261 to S1266) and inside `resources/analysis/statistics/genre-statistics.json` on main. Read again today:

| Data set | What its page says, 2026-12-23 | Our note |
|---|---|---|
| Lakh MIDI Dataset | CC BY 4.0; cite the page and Raffel's thesis (2016). The files were collected from public web pages; the author did not write them. https://colinraffel.com/projects/lmd/ | right (S1261) |
| GigaMIDI | CC BY-NC 4.0; non-commercial research or education only; access after accepting conditions; cite Lee and others 2025. https://huggingface.co/datasets/Metacreation/GigaMIDI | right (S1266) |
| Groove MIDI Dataset | CC BY 4.0, Google; cite Gillick and others 2019. https://magenta.tensorflow.org/datasets/groove | right (S1265) |
| tagtraum genre labels | "Research only, strictly non-commercial"; cite Schreiber 2015. https://www.tagtraum.com/msd_genre_datasets.html | right (S1263) |
| Last.fm tags | Research only, strictly non-commercial; Last.fm may advertise with work derived from the data. http://millionsongdataset.com/lastfm/ | right in S1264 and in the file's main list; the same file still says "licence unverified" in its Lakh block (line 314539 at 7299a328fd) |
| **Million Song Dataset** | Echo Nest data under the terms of its API, results of research may be published; companies are asked to write first; MusicBrainz years public domain, tags CC BY-NC-SA 2.0; code under the GPL. http://millionsongdataset.com/faq/ | **missing**: S1262 says that the site could not be read, and the file's main list has no licence for it. The site answers over plain HTTP today |
| FluidR3_GM SoundFont | MIT, Frank Wen. https://sources.debian.org/copyright/license/fluid-soundfont/3.1-5.3/ | right (`THIRD_PARTY_NOTICES.md` on main); the papers name no licence (ms:1936, tr:2249) |

**The MGChart paper names no licence and gives no citation for the data** (mg:770-771: "with the datasets' attribution"), and it does not say where the genre labels come from. A reader cannot see that three of the sources (GigaMIDI, tagtraum, Last.fm) are for non-commercial research only.
Proposed after "are kept, with the datasets' attribution.": "The Lakh MIDI Dataset (Raffel 2016) is under CC BY 4.0 and GigaMIDI (Lee et al. 2025) under CC BY-NC 4.0, for non-commercial research. For the Lakh files, artist names come from the
Million Song Dataset (Bertin-Mahieux et al. 2011) and genre labels from the tagtraum annotations (Schreiber 2015) and Last.fm tags, both for non-commercial research only."

**A question for the owner, not answered here:** `genre-statistics.json` holds statistics made from data that are for non-commercial research only, and lies in a repository under the MIT licence. S1266 says that GigaMIDI is "never shipped and held from release packaging".
In the C++, CMake and tool files on main that were searched (closed names left out), only the evidence tool and test or contract comments name the file, no product code. Whether a release archive or a public copy of the repository carries it was not checked.

**Proposals for the register:**

1. **Done (R66).** Fill the column from `rp735-licences-2026-12-23.tsv`: the table that the tool reads (`doc3-licences.tsv`, `build_sources.py:870`) takes the same key. Where both columns have a value, keep both, each with the name of the copy.
2. **Done (R66).** Change the column title in `SOURCES.md` to "Licence (as stated by the index or page, not checked by us)" and add a field `license_from` ("OpenAlex", "arXiv", "Crossref", "page", "copy we hold") with `license_read_on`. This is what the item asks for as an origin record.
3. **First part done (R66).** S1262: add the statement of the row above. In the next run of the statistics, give the Million Song Dataset its licence and drop "licence unverified".
4. The part of the item about labels on reference songs inside the product (R-IDEA-7782) is not touched here; it belongs to engineering.

### Applied (group R66, 2026-12-23, 03:09 to 03:30 EST)

Proposals 1 to 3 above are done, except the last part of 3 (the statistics file on main, which belongs to engineering). Nothing new was read on the web.

- `doc3-licences.tsv` now has one row for each statement: work, copy, licence, `license_from`, address, `read_on`, note. 439 rows for 401 works. The two tables of 2026-12-23 are its source and stay as they are.
- `sources.json` and `sources.csv` have `license_from` and `license_read_on`; `sources.json` also has `license_statements`, with address and note. `SOURCES.md` has the new column title, and origin and day in every cell.
- The licence of the arXiv copy and that of another copy are never merged. An OpenAlex label now names the copy that OpenAlex means (from the address in its record) and the day of the lookup.
- S1262 has the statement of the Million Song Dataset page.

| Works in the register: 693 | Before | After |
|---|---|---|
| With a licence statement | 362 | 681 |
| "unknown" or empty | 331 | 0 |
| "none found" (the 12 works above) | - | 12 |
| With an origin and a day beside the licence | 0 | 681 |
| With more than one statement | 0 | 95 |

Statements by origin: OpenAlex 349, arXiv 286, Crossref 73, page 42, DataCite 18, copy we hold 6, claim record 2.
"With a statement" is not "open": the counts by kind are in the table above.

**What the 58 labels describe.** The address in the OpenAlex record answers most of the question left open above:

| Label of the 58 | Works |
|---|---|
| Describes another copy (publisher, OpenReview, conference site, repository), so it need not be wrong | 48: 41 that differ, 7 too vague |
| Describes the arXiv copy itself and differs from what arXiv states | **6**: 2209.00182, 2209.00291, 2512.08296, 2610.33949, 2602.22450, 2505.12546 |
| Describes the arXiv copy itself and is too vague | 3: 2506.19085, 2304.07590, 2003.12206 |
| Not from OpenAlex | 1: 2010.05388. Its older label (CC BY 4.0) came from the venue field of a claim record (C04) and is kept as "copy not named", origin "claim record" |

OpenAlex can have been right on the day of its lookup (2026-12-03 or 04); arXiv was asked on 2026-12-23. A person who wants to pass on one of the six should follow arXiv.

**Checks.** Two builds gave the same bytes. The release check has 0 problems. A script compared old and new `sources.json`: only the licence fields, two summary counts and the date of the build differ; all rows of both tables
are found again in the register, and all 58 works show both statements. The release check now also fails for a work without a licence row and for a row without a work; one planted fault of each kind was found.

Found on the way:

- The tool wrote the address of the PDF folder as seen from the worktree that ran it, so a build from another worktree changed every row. It now always writes `docs/lab/pdf` for that folder.
- The SeraEdit deposit (Zenodo 23117392) has the label MIT. The claim record says that MIT is for the code and CC BY 4.0 for the article. The register keeps the label with this note.
- The table had a row for our own experiment X7, which is no longer in the register. The row was removed.
- For ten works the arXiv statement came from DataCite, not from arXiv: the nine without an arXiv number in the register and cs/0701157. They are marked so.

### Still open after this group

- Of the 183 labelled works where arXiv agrees with the label, 175 have an OpenAlex label. What arXiv states for them was not saved, so the register shows the OpenAlex label alone. 34 of these labels describe another copy; there the arXiv statement should stand beside it.
- The 121 labelled works without an arXiv number: labels still unchecked. Three claim-record values have no day of lookup; the day the record was read is given instead.
- In `genre-statistics.json` on main, the Million Song Dataset has no licence and the Lakh block says "licence unverified" (engineering, next run of the statistics).
- SeraEdit and M6(GPT)3: the full published texts. A person can probably open the first for free; the second is at IEEE.
- Kerby (2014): a person can probably open it; it is no longer needed.
- Twelve works without a licence statement, and whether the licence of a journal text differs from that of the arXiv copy where only one was found.
- The proposals for the papers wait for whoever edits them. Those for the register and the tool are applied (R66).
