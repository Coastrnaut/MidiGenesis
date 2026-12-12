# REV-02 fixes for C20

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 463 | C20-R1 | doi:10.1038/s41597-022-01143-6 | limitations | missed limitation added |
| 465 | C20-R1 | doi:10.1007/s10664-021-09961-9 | limitations, counterevidence | missed limitation added; contrary result added to counterevidence |
| 466 | C20-R1 | doi:10.1093/gigascience/giad113 | limitations, counterevidence | missed limitation added; contrary result added to counterevidence |
| 467 | C20-R1 | doi:10.1109/msr66628.2025.00115 | limitations, counterevidence | missed limitation added; contrary result added to counterevidence |
| 469 | C20-R1 | doi:10.3389/fninf.2017.00076 | limitations | missed limitation added |
| 470 | C20-R1 | arxiv:2509.05666 | limitations, counterevidence | missed limitation added; contrary result added to counterevidence |
| 471 | C20-R1 | arxiv:2402.07530 | limitations | missed limitation added |
| 472 | C20-R1 | arxiv:2008.01046 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 473 | C20-R2 | url:colinraffel.com/publications/ismir2014mir_eval.pdf | finding, entailment, limitations | finding overstated: conditions restored; entailment narrowed per the audit note; missed limitation added |
| 474 | C20-R2 | doi:10.1007/978-3-030-58595-2_41 | limitations | missed limitation added |
| 477 | C20-R2 | doi:10.5281/zenodo.3527749 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 478 | C20-R2 | doi:10.5334/tismir.4 | entailment, directness, limitations, counterevidence | entailment narrowed per the audit note; directness set to indirect; missed limitation added; contrary result added to counterevidence |
| 479 | C20-R3 | doi:10.1145/3298689.3347058 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 480 | C20-R3 | arxiv:1707.05589 | limitations | missed limitation added |
| 481 | C20-R3 | doi:10.1007/978-3-030-58595-2_41 | limitations | missed limitation added |
| 482 | C20-R3 | arxiv:1306.1461 | limitations, counterevidence | missed limitation added; contrary result added to counterevidence |
| 484 | C20-R4 | url:jmlr.org/papers/v22/20-303.html | limitations, counterevidence | missed limitation added; contrary result added to counterevidence |
| 486 | C20-R4 | doi:10.1145/3351095.3372873 | finding, entailment, limitations | finding overstated: conditions restored; entailment narrowed per the audit note; missed limitation added |
| 487 | C20-R4 | arxiv:1909.06674 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 488 | C20-R4 | doi:10.5334/tismir.4 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 489 | C20-R4 | doi:10.1007/s10844-013-0249-4 | limitations | missed limitation added |
| 491 | C20-R4 | doi:10.1162/comj_a_00147 | finding, entailment, limitations | finding overstated: conditions restored; entailment narrowed per the audit note; missed limitation added |
| 492 | C20-R4 | arxiv:2512.00651 | limitations | missed limitation added |

## Not applied
- none

## Reason wording for the lead
- C20-R1: a source pin is insufficient: Malka shows 9-31% not bitwise identical under full pinning plus a 2020 tool-update collapse; Antunes, compiler and library versions break bitwise identity; Mikaitis, libm results differ by implementation; Melis 7.2, FP-ordering nondeterminism as large as seed effects. Describe the current result as same-build repeatability (Plesser Table 1, Antunes Sec 2, which adds that even this is not guaranteed in parallel HPC settings).
- C20-R2: the removal half rests on mir_eval (overstated: most metrics agreed; removal argued, not tested) and Musgrave (the only link that holds an interface fixed, for one pipeline); mirdata and Six support only the confound half, and Six is indirect.
- C20-R3: only Melis (noise estimate, 1.0 ppl robust gap) and Musgrave (10 runs, CIs) state sensitivity; Dacrema reports none and Sturm's AF result is a single partition.
- C20-R4: only Pineau shows outsiders actually using artifacts (and 57% of reviewers given code did not look at it); Raji (internal audit), Raff (independent reimplementation), Boutard (preservation, overstated) and Siddiq support preconditions or incompleteness, not inspection.
