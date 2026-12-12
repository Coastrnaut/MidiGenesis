# REV-02 fixes for C05
| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 98 | C05-R1 | arxiv:2210.03629 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 99 | C05-R1 | arxiv:2305.11738 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 100 | C05-R1 | arxiv:2302.04761 | entailment, limitations | supports-narrowly; missed limitation |
| 102 | C05-R1 | doi:10.1145/3689728 | entailment, limitations | supports-narrowly; missed limitation |
| 103 | C05-R2 | arxiv:2405.15793 | entailment, limitations | supports-narrowly; missed limitation |
| 104 | C05-R2 | arxiv:2310.06770 | entailment, limitations | supports-narrowly; missed limitation |
| 106 | C05-R2 | arxiv:2609.38257 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 108 | C05-R3 | arxiv:2405.15793 | entailment, limitations | supports-narrowly; missed limitation |
| 109 | C05-R3 | arxiv:2304.05128 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 110 | C05-R3 | doi:10.1162/tacl_a_00713 | entailment, limitations | supports-narrowly; missed limitation |
| 112 | C05-R3 | doi:10.31224/7995 | limitations | missed limitation |
| 113 | C05-R3 | arxiv:2611.10063 | entailment, limitations | supports-narrowly; missed limitation |
| 114 | C05-R4 | arxiv:2503.13657 | entailment, limitations | supports-narrowly; missed limitation |
| 115 | C05-R4 | arxiv:2505.00212 | locator, limitations | locator: abstract figures are four-cell means of Table 1 |
| 116 | C05-R4 | doi:10.1145/3491102.3517582 | entailment, directness, limitations | directness direct -> indirect; the older limitations sentence calling it direct is left as written |
| 118 | C05-R4 | arxiv:2608.25920 | entailment, limitations | supports-narrowly; missed limitation |
## Not applied
- link 116: the existing limitations sentence "Directness: direct under the C04-C06 label" was not removed (outside the allowed corrections); the added limitation records the REV-02 indirect judgement.
## Reason wording for the lead
- C05-R2: the stated mechanism (a malformed edit fails visibly) is isolated by none of its three links: the SWE-agent edit arm bundles view feedback and has no rejection, SWE-bench is single-shot with harness patch auto-repair, and in the diffusion study the other bounded interface (token-level editing) scored below rewrite.
- C05-R4: the SymTrace repair result uses automated node detection, not human attribution, and its human agreement is per-category as low as kappa 0.374.
