# REV-02 fixes for C06
| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 120 | C06-R1 | arxiv:2305.11738 | entailment, limitations | supports-narrowly; missed limitation |
| 121 | C06-R1 | arxiv:2304.05128 | finding, entailment, limitations, counterevidence | finding overstated: richer formats help generally, not monotonically (Table 2, p.9) |
| 122 | C06-R1 | doi:10.31224/7995 | limitations, counterevidence | missed limitation |
| 123 | C06-R2 | arxiv:2310.01798 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 124 | C06-R2 | doi:10.18653/v1/2024.findings-acl.826 | entailment, directness, limitations, counterevidence | directness direct -> indirect |
| 125 | C06-R2 | doi:10.1109/icst.2019.00020 | locator, entailment, limitations | locator: passage follows the RQ3 summary on PDF p.8; Table X on p.9 |
| 128 | C06-R2 | doi:10.18653/2026.emnlp-main.2092 | entailment, directness, limitations | directness direct -> indirect |
| 129 | C06-R2 | arxiv:2604.17338 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 130 | C06-R2 | doi:10.18653/v1/2023.acl-long.910 | entailment, limitations | supports-narrowly; missed limitation |
| 134 | C06-R3 | arxiv:2305.11738 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 135 | C06-R3 | arxiv:2303.17651 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 136 | C06-R3 | arxiv:2304.05128 | limitations | missed limitation |
| 137 | C06-R3 | doi:10.18653/2026.emnlp-main.2337 | entailment, directness, counterevidence | directness direct -> indirect |
| 138 | C06-R3 | arxiv:2410.08105 | entailment, limitations | supports-narrowly; missed limitation |
| 140 | C06-R3 | doi:10.1038/s41598-025-27846-5 | limitations, counterevidence | missed limitation |
| 141 | C06-R3 | arxiv:2411.17501 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 142 | C06-R3 | openalex:w7223158108 | limitations, counterevidence | missed limitation |
| 143 | C06-R4 | arxiv:2310.01798 | entailment, limitations | supports-narrowly; missed limitation |
| 144 | C06-R4 | doi:10.1162/tacl_a_00713 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
| 145 | C06-R4 | arxiv:2402.08115 | counterevidence | missed limitation |
| 148 | C06-R4 | doi:10.31224/7995 | entailment, limitations | supports-narrowly; missed limitation |
| 151 | C06-R4 | arxiv:2510.20270 | entailment, limitations, counterevidence | supports-narrowly; missed limitation |
## Not applied
- none
## Reason wording for the lead
- C06-R2 (narrow): every confinement link uses an oracle location (Tyen 124, Liu 125), a prompt instruction (Zhu 128, Chai 129) or the system's own retrieval (RARR 130); none tests a location supplied by a sound check against unrestricted revision in the same loop, and none tests the re-check clause (as the reason concedes).
- C06-R3 (narrow): two of eight links are capped by design at 3-4 rounds (CRITIC 134, Self-Refine 135) and one uses uninformative feedback (Javaji 137); the substantive support is Self-Debug 136, Adnan 140 and, for cost only, Zheng 138.
