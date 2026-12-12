# REV-02 fixes for C01

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 0 | C01-R1 | arxiv:2306.00110 | entailment, limitations | per audit |
| 1 | C01-R1 | arxiv:2201.10936 | finding, entailment, directness, limitations, counterevidence | finding drops "adhere closely" for chords (F1 .561); indirect (trained seq2seq, no LLM) |
| 2 | C01-R1 | doi:10.5281/zenodo.5574609 | entailment, directness, limitations | indirect: plans from existing songs, trained generator |
| 3 | C01-R1 | doi:10.48550/arxiv.2609.23665 | entailment, limitations | per audit |
| 4 | C01-R1 | doi:10.48550/arxiv.2607.11334 | finding, locator, entailment, limitations | finding states schedule-relaxed 48.1% and stored-blueprint 35.4% vs 7.9% raw; locator Sec 5.1 PDF pp.5-6, Fig. 3 p.7 (checked) |
| 5 | C01-R2 | acl:2024.findings-acl.373 | entailment, limitations | per audit |
| 6 | C01-R2 | arxiv:2201.11227 | entailment, limitations | per audit |
| 7 | C01-R2 | doi:10.18653/v1/2021.emnlp-main.779 | entailment, limitations | per audit |
| 9 | C01-R2 | doi:10.48550/arxiv.2305.13971 | entailment, limitations | per audit |
| 11 | C01-R3 | arxiv:2605.13431 | entailment, limitations, counterevidence | tempo and time-signature counter-result added |
| 12 | C01-R3 | arxiv:2306.00110 | entailment | per audit |
| 14 | C01-R3 | doi:10.1007/978-3-031-37703-7_18 | entailment, limitations | per audit |
| 15 | C01-R3 | doi:10.18653/v1/2023.emnlp-main.985 | entailment, limitations | per audit |
| 19 | C01-R3 | doi:10.48550/arxiv.2305.12295 | entailment, limitations | per audit |
| 20 | C01-R4 | doi:10.48550/arxiv.2407.04331 | entailment, limitations | per audit |
| 21 | C01-R4 | arxiv:2306.00110 | limitations | per audit |
| 22 | C01-R4 | doi:10.48550/arxiv.2607.11334 | entailment, directness, limitations | indirect: serial-row properties, not compiler fields |
| 23 | C01-R4 | doi:10.48550/arxiv.2609.23665 | entailment, limitations | per audit |

## Not applied
- none

## Reason wording for the lead
- C01-R1: rests on two confounded preprint comparisons (MuseCoco: unmatched prompt sets, trained realiser; twelve-tone harness: plan bundled with verify-repair and call count) plus indirect trained-generator evidence (FIGARO, Dai); "should" implies a comparison no source isolates.
- C01-R2: syntax checks detect syntax, not semantics; decoding-time constraint (Synchromesh, PICARD, GCD) differs from post-hoc rejection, and GCD is unavailable for API models; the invalidity range (5.4% GPT-4 in distribution to 70.6% an 8B editor) is not a pooled estimate.
- C01-R3: all non-music links are indirect; nl2spec correction was done by the authors knowing the intended meanings; Text2Score planner-tracking holds for key and instruments only (smaller planners beat GPT-5.1 on tempo and time signature).
- C01-R4: the code-enforcement link (twelve-tone harness, link 22) is indirect; header copies (key, metre, tempo) are not note-level adherence; MusicConstraintBench key family accepts relative keys; no cited source tests a compiler.
