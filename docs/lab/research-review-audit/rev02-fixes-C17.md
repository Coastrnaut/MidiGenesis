# REV-02 fixes for C17

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 395 | C17-R1 | doi:10.5281/zenodo.4245389 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 396 | C17-R1 | doi:10.1109/tmm.2022.3161851 | entailment, limitations, counterevidence | entailment narrowed per the audit note; missed limitation added; contrary result added to counterevidence |
| 397 | C17-R1 | arxiv:2209.00182 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 399 | C17-R1 | doi:10.5281/zenodo.1492519 | directness, limitations | directness set to indirect; missed limitation added |
| 402 | C17-R1 | arxiv:2612.00553 | entailment, locator, limitations, counterevidence | locator corrected and checked in the PDF; entailment narrowed per the audit note; missed limitation added; contrary result added to counterevidence |
| 403 | C17-R2 | arxiv:2010.07518 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 404 | C17-R2 | doi:10.5281/zenodo.1415037 | entailment, limitations, counterevidence | entailment narrowed per the audit note; missed limitation added; contrary result added to counterevidence |
| 409 | C17-R2 | doi:10.5281/zenodo.3527870 | limitations | missed limitation added |
| 410 | C17-R3 | arxiv:2108.05064 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 411 | C17-R3 | arxiv:2010.07518 | limitations | missed limitation added |
| 412 | C17-R3 | arxiv:1907.01164 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 413 | C17-R3 | arxiv:2210.02829 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 414 | C17-R3 | doi:10.30535/mto.17.1.8 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 415 | C17-R3 | doi:10.5281/zenodo.5574609 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 416 | C17-R3 | doi:10.30535/mto.28.3.8 | entailment, limitations, counterevidence | entailment narrowed per the audit note; missed limitation added; contrary result added to counterevidence |
| 419 | C17-R4 | doi:10.1109/taffc.2017.2737984 | limitations | missed limitation added |
| 420 | C17-R4 | arxiv:2010.06230 | entailment, directness, limitations, counterevidence | entailment narrowed per the audit note; directness set to indirect; missed limitation added; contrary result added to counterevidence |
| 421 | C17-R4 | arxiv:2511.19342 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |

## Not applied
- none

## Reason wording for the lead
- C17-R1: the audit puts no reason at risk; it confirms the reviewer objection that four of five counted links are 2018-2022 models tested on short outputs, that the only recent one (Aria) tests interruption-return and itself shows guidance/fine-tuning as alternatives, that 'needs a coordinating mechanism' is inference (StructureNet is phrase-scale, so indirect), and that Aria's offline return for base is 58%. Wording should keep 'the models tested' and state the shortfall for Aria as human-judged only.
- C17-R2: repeated phrases are pervasive in one Chinese pop corpus with repetition-defined segmentation; Harmonix shows label recurrence only; Van Balen's recurrence effect is small and timbral; none shows more repetition is better.
- C17-R3: seam evidence is phrase-scale (4-bar gaps, 16-bar crops), not section transitions (Pati: no listener preference; Tan: Copy baseline untested; Chang: dissimilar contexts untested); Dai 2020 (two links), Dai 2021 (same lab) and Tan 2022 all use POP909 and are not independent, and Dai 2021's rate match is partly by construction.
- C17-R4: separability holds by construction (MorpheuS uses the template's own profile; Guo has fixed 4 bars and is indirect); Ebrahimzadeh's tension tokens cut density accuracy to 0.62 and follow tension only moderately (r 0.50); the three use two different tension models.
