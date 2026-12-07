# REV-02 fixes for C04

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 72 | C04-R1 | doi:10.5281/zenodo.14877425 | entailment, limitations | per audit |
| 73 | C04-R1 | doi:10.18653/v1/2024.acl-long.810 | limitations | per audit |
| 74 | C04-R1 | doi:10.1145/3672459 | limitations | per audit |
| 75 | C04-R1 | doi:10.18653/v1/2024.naacl-long.15 | entailment, limitations | per audit |
| 76 | C04-R1 | doi:10.1145/3491102.3517582 | entailment, limitations | per audit |
| 77 | C04-R1 | arxiv:2010.05388 | limitations, counterevidence | per audit |
| 78 | C04-R1 | doi:10.1145/3313831.3376739 | limitations | per audit |
| 79 | C04-R2 | arxiv:2308.00352 | entailment | per audit |
| 80 | C04-R2 | doi:10.1145/3672459 | limitations, counterevidence | per audit |
| 81 | C04-R2 | arxiv:2405.09901 | entailment, limitations | per audit |
| 82 | C04-R2 | doi:10.18653/v1/2024.acl-long.269 | limitations | per audit |
| 83 | C04-R2 | doi:10.1145/3672456 | entailment, limitations | per audit |
| 84 | C04-R2 | doi:10.1145/3643757 | entailment, limitations, counterevidence | per audit |
| 85 | C04-R2 | doi:10.1109/icra57147.2024.10610676 | limitations | per audit |
| 86 | C04-R2 | arxiv:2610.06481 | limitations, counterevidence | per audit |
| 87 | C04-R3 | arxiv:2306.09896 | locator, limitations | locator: 33.3% to 52.6% is Sec 4.3/Table 1, PDF p.8 (checked) |
| 88 | C04-R3 | arxiv:2402.08115 | directness | directness set to direct (audit) |
| 89 | C04-R3 | arxiv:2407.00215 | finding, limitations | finding no longer says teams beat the model alone on comprehensiveness (Fig. 6) |
| 90 | C04-R3 | arxiv:2206.05802 | locator, entailment, limitations | locator: results are Sec 3.3, p.8 (checked) |
| 93 | C04-R4 | arxiv:2610.07261 | entailment, limitations, counterevidence | reactive detector tied the planner on sequential scenarios added as counterevidence |
| 94 | C04-R4 | doi:10.1109/tse.2013.28 | limitations | per audit |
| 97 | C04-R4 | arxiv:2601.13295 | limitations | per audit |

## Not applied
- none

## Reason wording for the lead
- C04-R1: music support is ComposerX only, where roles are confounded with extra calls and the reviewer loop; ChatDev, Self-collaboration and SPP (demonstrations) also bundle roles with other changes; AI Chains, Cococo and the AI Song Contest are human-steered.
- C04-R2: gains are all unmatched for tokens (MapCoder about 33x, AECP +46% output tokens, Self-Planning about 11x); Self-Planning's headline is against a zero-shot baseline; CodePlan needed oracle re-iteration; no budget-matched single agent following the same partition (AECP Single led on easy and medium tasks).
- C04-R3: the gain comes from a sound verifier or external test signal plus resampling (Stechly, Olausson), not critique content; CriticGPT and Saunders assist humans rather than drive automatic repair; link 89 overstated team comprehensiveness.
- C04-R4: rests on one hand-built preprint (NP-Bench, hand-seeded scopes) and one observational/controlled-channel benchmark (CooperBench, which separates spatial conflict avoidance from semantic success); Brun is retrospective software history.
