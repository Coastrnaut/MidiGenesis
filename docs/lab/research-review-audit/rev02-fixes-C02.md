# REV-02 fixes for C02

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 24 | C02-R1 | arxiv:2405.09901 | entailment, limitations, counterevidence | per audit |
| 25 | C02-R1 | doi:10.1109/icassp43922.2022.9747802 | entailment, limitations | per audit |
| 26 | C02-R1 | doi:10.1109/icassp49357.2023.10095098 | limitations | per audit |
| 28 | C02-R1 | arxiv:2510.05881 | entailment, limitations, counterevidence | per audit |
| 29 | C02-R1 | arxiv:1612.04742 | entailment, limitations | per audit |
| 30 | C02-R2 | doi:10.1109/tmm.2022.3161851 | entailment, limitations, counterevidence | per audit |
| 32 | C02-R2 | doi:10.1109/taffc.2017.2737984 | limitations | per audit |
| 33 | C02-R2 | doi:10.1007/978-3-031-90167-6_1 | entailment, limitations | per audit |
| 35 | C02-R3 | arxiv:2010.07518 | entailment, limitations | per audit |
| 36 | C02-R3 | doi:10.5281/zenodo.7316611 | locator, entailment, limitations, counterevidence | locator Sec 3.2 pp.126-127 (checked); closure equal to unconditioned CP added as counterevidence |
| 37 | C02-R3 | arxiv:2209.00182 | limitations | per audit |
| 38 | C02-R3 | doi:10.5281/zenodo.4245421 | limitations | per audit |
| 40 | C02-R3 | doi:10.1525/mp.2014.31.5.397 | limitations | per audit |
| 41 | C02-R4 | arxiv:2305.15771 | entailment, limitations | per audit |
| 42 | C02-R4 | arxiv:2310.01798 | entailment, directness, limitations, counterevidence | indirect: QA accuracy, no lint arm |
| 43 | C02-R4 | doi:10.1162/tacl_a_00713 | entailment, limitations, counterevidence | per audit |
| 45 | C02-R4 | arxiv:2310.08118 | limitations | per audit |
| 46 | C02-R4 | arxiv:2405.20625 | entailment, limitations | per audit |
| 47 | C02-R4 | doi:10.52202/075280-3459 | entailment, limitations, counterevidence | Fast Downward 95%/100% added as counterevidence |
| 48 | C02-R4 | doi:10.31224/7995 | entailment, limitations, counterevidence | contract-first result (23.17% to 18.67%) added as counterevidence |

## Not applied
- none

## Reason wording for the lead
- C02-R1: heterogeneous trained-model studies; only Wang gives baselines the same form labels, so equal-information comparisons are largely absent (SFS floor baseline, MELONS copying by construction, Lattner template leakage, C&E extra pretraining data); no source tests an LLM-written form plan.
- C02-R2: only MorpheuS recurs by construction; Theme Transformer recurrence is learned ("by construction" overstates it) and its authors report no development; Yin-Yang is the only development evidence and its refiner rewrites each operation.
- C02-R3: Dai 2020, Dai 2022 and Naruse all use POP909; Dai 2020 is major mode only and long notes concentrate at section ends; Naruse shows boundary placement only (closure equals an unconstrained model).
- C02-R4: no planning link has a budget-matched resampling arm; gains may come from retries (binary 74% vs detailed 86%); StruSpec compares only with generic verifier feedback; a sound planner far exceeds LLM+VAL (Guan); StruSpec also finds up-front structure lowered first-attempt satisfaction.
