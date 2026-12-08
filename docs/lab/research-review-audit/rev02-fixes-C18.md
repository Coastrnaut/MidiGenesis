# REV-02 fixes for C18

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 423 | C18-R1 | ismir:2013-210 | finding, entailment, limitations, counterevidence | finding overstated: conditions restored; entailment narrowed per the audit note; missed limitation added; contrary result added to counterevidence |
| 425 | C18-R1 | ismir:2005-mandel | limitations | missed limitation added |
| 426 | C18-R1 | doi:10.1109/ijcnn.2019.8851988 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 427 | C18-R1 | doi:10.5281/zenodo.849592 | limitations | missed limitation added |
| 428 | C18-R2 | doi:10.1007/978-3-031-34732-0_24 | entailment, counterevidence | entailment narrowed per the audit note; contrary result added to counterevidence |
| 429 | C18-R2 | doi:10.5334/tismir.116 | finding, entailment, counterevidence | finding overstated: conditions restored; entailment narrowed per the audit note; contrary result added to counterevidence |
| 430 | C18-R2 | ismir:2015-janssen | finding, entailment, limitations | finding overstated: conditions restored; entailment narrowed per the audit note; missed limitation added |
| 431 | C18-R2 | doi:10.5281/zenodo.1417134 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 433 | C18-R3 | doi:10.1080/09298215.2024.2423610 | entailment, limitations, counterevidence | entailment narrowed per the audit note; missed limitation added; contrary result added to counterevidence |
| 434 | C18-R3 | ismir:2017-bittner | finding, entailment, limitations, counterevidence | finding overstated: conditions restored; entailment narrowed per the audit note; missed limitation added; contrary result added to counterevidence |
| 435 | C18-R3 | doi:10.1371/journal.pone.0316963 | limitations | missed limitation added |
| 436 | C18-R3 | doi:10.1140/epjds/s13688-025-00531-3 | limitations | missed limitation added |
| 437 | C18-R4 | doi:10.1007/s42979-022-01220-y | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 438 | C18-R4 | arxiv:2509.13658 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 439 | C18-R4 | arxiv:2407.14364 | entailment, limitations | entailment narrowed per the audit note; missed limitation added |
| 440 | C18-R4 | arxiv:2509.16662 | limitations | missed limitation added |
| 441 | C18-R4 | doi:10.5920/jcms.950 | limitations | missed limitation added |

## Not applied
- none

## Reason wording for the lead
- C18-R1 (minor): the same-artist-baseline and rhythm-feature clauses rest on Flexer 2009 (and Mandel/Nasrullah via classification gaps); Kell 2013 supports only generic audio-timbre consistency, measured between 2-minute excerpts. All four sources are audio-only.
- C18-R2 (wording, not support): 'transformed recurrence ... detected at about annotator level' rests on Janssen 2015, whose ground truth is almost-identical occurrences with an oracle threshold, and Krause 2021, whose ~0.8 is a same-score performance split (cross-opera F 0.10-0.15). The supported wording is near-identical recurrence within known tune families.
- C18-R3: position effects in real corpora are tiny (eta2 about .001 in Neto 2024, .018 in Neto 2025); Schweiger studies user playlists and Bittner is a smoothness pilot; none tests generated sequences.
- C18-R4 (wording): '5-10% exact copying in audio' (Batlle-Roca) is a group-level significance floor, not a per-item detection floor; Yin and SSIMuse give no operating-point miss rates. 'Measured, method-dependent floors' holds only for Choi (recall 0.34-0.41 at precision ~0.9).
