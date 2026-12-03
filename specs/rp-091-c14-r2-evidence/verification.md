# Verification trace: RP-091 (C14-R2)

Date 2026-12-03. Snapshot of `lit/C14.json` before the edit: scratch `sk-c14/C14.before-rp091.json` (taken after
RP-090). Existing C14-R2 keys before merge: arxiv:2405.01480, doi:10.5281/zenodo.849964, arxiv:2407.01502 (links);
arxiv:2405.01480, doi:10.1016/j.cor.2022.105857 (contrary). No candidate was a duplicate.

Text extracted with `pdftotext -layout` from the `docs/pdf/` files; each sha256 recomputed and compared with the
scout's `cache_sha256` (4/4 match). Identity via OpenAlex (bearer header) and Crossref; queries logged in
`lit/search-log-C14.jsonl` with notes starting `RP-091 C14-R2`.

| Work key | Identity | Cache file | sha256 | Locator read | Decision | Destination | Note |
|---|---|---|---|---|---|---|---|
| doi:10.52202/068431-0988 | Crossref + OpenAlex W7133224025 (NeurIPS 2022), 5 authors; arXiv 2209.11379 v1 read | arxiv-2209.11379.pdf | match | Abstract; Sec 2 informal theorem (convex case: a weight sweep explores the front); Sec 4 experiments | include, indirect | contrary (scout-contra) | Empty `openalex` filled; bearing appended: convex-case only, a sweep is not one fixed weighting; both IDs recorded once |
| url:proceedings.mlr.press/v119/zhang20i.html | OpenAlex W3034728050 (arXiv 2006.04655 record); PMLR v119 PDF | pmlr-v119-zhang20i.pdf | match | Abstract; Sec 1: random hypervolume scalarizations converge to the whole Pareto frontier | include, indirect | contrary (scout-contra) | Empty `openalex` filled; bearing appended: a randomized family is many scores; supports the existing concession |
| doi:10.1145/3514233 | Crossref + OpenAlex W4221016682 (TOSEM 2023); arXiv 2202.03728 v1 read | arxiv-2202.03728.pdf | match | Abstract; Sec 1 RQ1-RQ3 (pp. 4-5); Sec 2.3 (p. 7, diversity escapes local optima) | include, indirect | links (scout-eval) | Entailment appended: gain is solution quality under the weights, not measured trade-off coverage; does not overturn X7 |
| doi:10.1007/s11047-018-9685-y | Crossref + OpenAlex W2807637204 (Natural Computing 17, 585-609) | emmerich2018-natcomp.pdf | match | Proposition 9 and Fig. 2 (article p. 591, PDF p. 7); Fig. 3 Chebyshev | include, indirect | links (scout-eval) | Entailment appended: corroborates Akhter's mechanism, not independent; locator figure corrected in limitations |

Analyze fix M1 applied: no scout text was replaced; narrowing sentences appended to `entailment`, `bearing` or
`limitations`; empty `openalex` fields filled only with the resolved ID.

Directness: no label changed. Akhter et al. remains the counted "direct" link by the round-2 review label, although
it is not a music study (flag for the lead's re-review). No new link is direct; all merged items `music_domain: false`.

Argument note rewritten (4 sentences): Akhter (Emmerich and Deutz unreviewed), Freitas and Guimaraes, Kapoor (first
conjunct only), Chen and Li (unreviewed, narrowed); concedes the weight-sweep and random-scalarization objections
(Xin et al., Golovin and Zhang, unreviewed) by narrowing to one fixed weighting; states X7 with numbers only (median
8 of 10 nondominated, expected with five objectives on a pool of ten; near-zero correlations, median |rho| <= 0.22,
read as neither conflict nor agreement; 0.68 vs 0.70 random) (analyze fix M2).

Checks: R1, R3, R4 and claim-level fields identical to the snapshot; old R2 links and contrary unchanged; JSON
parses; `claim-evidence-matrix.csv` unchanged.

Counts: counted 3 (1 direct by label), unchanged; merged 2 links and 2 contrary entries, all indirect, awaiting
re-review.

Checklist `checklists/evidence.md` (0/18 checked) stays open for the independent reviewer, per the lead's standing
decision; implementation proceeded.

**Status: implemented, awaiting re-review.**
