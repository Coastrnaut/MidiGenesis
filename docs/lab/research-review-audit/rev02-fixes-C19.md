# REV-02 fixes for C19

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 442 | C19-R1 | doi:10.1007/s10723-006-9055-3 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 443 | C19-R1 | doi:10.1002/cpe.3035 | finding, entailment, limitations | finding overstated: conditions restored; entailment narrowed per the audit note; missed limitation added |
| 445 | C19-R1 | doi:10.1002/cpe.6544 | finding, locator, limitations | finding overstated: conditions restored; locator corrected and checked in the PDF; missed limitation added |
| 446 | C19-R2 | doi:10.1007/s42979-022-01220-y | limitations, counterevidence | missed limitation added; contrary result added to counterevidence |
| 447 | C19-R2 | doi:10.1007/s10618-022-00835-2 | limitations | missed limitation added |
| 449 | C19-R2 | arxiv:2107.09889 | limitations | missed limitation added |
| 451 | C19-R3 | doi:10.1038/s42256-024-00878-8 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 452 | C19-R3 | doi:10.1145/3458723 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 453 | C19-R3 | doi:10.1609/aies.v8i1.36528 | limitations | missed limitation added |
| 455 | C19-R3 | arxiv:2105.05241 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 457 | C19-R4 | arxiv:2405.00492 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 458 | C19-R4 | doi:10.3389/fnins.2017.00147 | entailment, directness, limitations | entailment narrowed per the audit note; directness set to indirect; missed limitation added |
| 459 | C19-R4 | doi:10.1140/epjds/s13688-023-00377-7 | entailment, directness, limitations | entailment narrowed per the audit note; directness set to indirect; missed limitation added |
| 460 | C19-R4 | doi:10.1038/s41598-024-70027-z | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 461 | C19-R4 | doi:10.3389/fpsyg.2023.1175682 | limitations | missed limitation added |
| 462 | C19-R4 | doi:10.31234/osf.io/wtd8n | limitations, counterevidence | missed limitation added; contrary result added to counterevidence |

## Not applied
- none

## Reason wording for the lead
- C19-R1: three indirect scientific-workflow links show that recorded lineage can be queried or differenced under conditions (PDIFF: similar traces, no guarantees; ProvLake overhead on 8 workflows, not the whole cluster); none addresses completeness, tamper-evidence or authorship.
- C19-R2: Malandrino's baseline cutoffs were fitted on its own knowledge base; Liu tunes on 80% of a synthetic set and tests positives only (no false-positive rate); Yin has no copying ground truth; none tests the MidiGenesis screen.
- C19-R3: Longpre, Agnew and Bandy show unaudited licence metadata missing, wrong or silent on restrictions; Gebru's datasheets are unverified self-reports; no source addresses AI-involvement marking.
- C19-R4: music links mostly support narrowly: Madison (458) shows a monotonic, not inverted-U, relation and is indirect; O'Toole (459) is indirect (chart longevity among hits); Albury (461) found no relation between computed information content and liking; only O'Toole measures novelty against a reference set.
