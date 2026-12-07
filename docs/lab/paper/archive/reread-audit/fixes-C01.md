# RP-176 fixes for C01

Source audit: docs/lab/paper/archive/reread-audit/reread-C01.json (pin 541a5aa6). lit/C01.json was unchanged since the pin, so every
record fix compared current == pinned. Each applied record fix has a wording_log entry in lit/C01.json. All links
already end with a boolean music_domain (no change needed).

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C01-R1 | arxiv:2201.10936 | identity (title) | applied | title set to the cached ICLR 2023 / arXiv v4 title 'FIGARO: Controllable Music Generation using Expert and Learned Features' (checked against PDF p.1) |
| 2 | C01-R1 | arxiv:2201.10936 | reference (manuscript line 829) | manuscript item | not a link-record field; listed below for the lead |
| 3 | C01-R1 | doi:10.48550/arxiv.2609.23665 | manuscript (line 1015) | manuscript item | listed below for the lead (same sentence as row 11) |
| 4 | C01-R2 | acl:2024.findings-acl.373 | locator | applied | checked: 'Format Correctness Evaluation' and 'Task-wise Metrics' text on printed p.6259 (PDF p.8); Table 5 and Fig. 7 caption on printed p.6260 (PDF p.9) |
| 5 | C01-R2 | arxiv:2201.11227 | finding (major) | applied | Table 2 (PDF p.7) checked: GPT-3 13B valid 43% base, 66% +CSD, 72% +CSD+TST (SQL); 55% -> 100% +CSD (Vega-Lite); 76% -> 95% +CSD (SMCalFlow); SMCalFlow valid with CSD 95/97/97 (min 95), with CSD+TST 98/97/99 (min 97) |
| 6 | C01-R3 | arxiv:2605.13431 | limitations | applied | quoted phrase 'formatting translation gap during generation' and the 75/150 BPM example checked verbatim on PDF p.6 |
| 7 | C01-R3 | arxiv:2605.13431 | manuscript (line 111) | manuscript item | listed below; 83.15% / 55.07% instrument match checked in Table 2 |
| 8 | C01-R3 | arxiv:2605.13431 | manuscript (line 1047) | manuscript item | listed below |
| 9 | C01-R3 | arxiv:2306.00110 | locator | adapted | audit fix applied with one correction: in the cached PDF Table 12 lies wholly on PDF p.16 (p.15 holds only the App. B.3 text referring to it), so 'Table 12 (PDF pp.15-16)' became 'Table 12 (PDF p.16)' |
| 10 | C01-R4 | doi:10.48550/arxiv.2407.04331 | limitations (major) | applied | Abstract quote 'often fails to respond adequately to new, fine-grained bar-level control signals' checked verbatim (13 words); Sec 5.1.4 confirmed not to say how chords are identified; K = 15 in Table 2 caption and Fig. 5 |
| 11 | C01-R4 | doi:10.48550/arxiv.2609.23665 | manuscript (line 1015) | manuscript item | duplicate of row 3 (same sentence cited under R1 and R4) |

Counts: applied 5, adapted 1, obsolete 0, declined 0; manuscript items 5 (4 distinct sentences).

## Needs round-14 review

None: no defect in reread-C01.json has changes_counted true or fix_kind uncount_via_review. The two major defects
(rows 5 and 10) correct finding/limitations wording without changing any link's counted status.

## Manuscript fixes for the lead

- line 829: current '- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Generating Symbolic Music with Fine-Grained Artistic Control. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.' -> fix '- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Controllable Music Generation using Expert and Learned Features. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.' (arxiv:2201.10936; audit defect 2)
- line 1015: current 'Across families, zero-shot general LLMs did far worse on bar-duration bookkeeping (at most 0.248) and length (at most 0.281) than the two strongest did on key (0.719 and 0.767); a 4B model trained on the benchmark's deterministic verifiers, with no plan layer, reached 0.580 all-satisfied over all items (Liu and Tang 2026).' -> fix 'Across families, zero-shot general LLMs did far worse on the metre family, which checks the requested time signature and every bar's duration (at most 0.248), and on length (at most 0.281) than the two strongest did on key (0.719 and 0.767); a 4B model trained on the benchmark's deterministic verifiers, with no plan layer, reached 0.580 all-satisfied over all items (Liu and Tang 2026).' (doi:10.48550/arxiv.2609.23665; audit defect 1 under C01-R1 and defect 1 under C01-R4, same sentence)
- line 111: current 'Text2Score's matched comparison favours its plan route mainly on validity and bar bookkeeping; direct LLM writing (ComposerX) was valid for half of the prompts, but on those it matched the requested key and time signature every time.' -> fix 'Text2Score's matched comparison favours its plan route mainly on validity, bar bookkeeping and instrument match (83.15% against 55.07% on valid files); direct LLM writing (ComposerX) was valid for half of the prompts, but on those it matched the requested key and time signature every time.' (arxiv:2605.13431; audit defect 2)
- line 1047: current 'Any general statement that plans beat direct notes is therefore Text2Score's result, about trained executors and mainly validity and bar bookkeeping, and not ours.' -> fix 'Any general statement that plans beat direct notes is therefore Text2Score's result, about trained executors and mainly validity, bar bookkeeping and instrument match, and not ours.' (arxiv:2605.13431; audit defect 3)
