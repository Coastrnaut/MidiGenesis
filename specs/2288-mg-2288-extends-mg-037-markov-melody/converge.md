# Outside converge: MG-2288
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged

Note: tasks.md boxes T001..T009 are all `[ ]`, but the code and both tests exist on fc642405e1 and passed in gate 2; boxes
were not ticked (outside reader).

Entry chain ("AN"): `midigenesis analyze FILE --markov-compare` — src/cli/main.cpp:3838 → cmdAnalyze :971 → flag table :159
→ :1059-1060 analysis::markovMotifComparison → src/analysis/markov_compare.cpp:68 (baseline corpus :70 via
src/generators/catalog.cpp:170 markovBaselineCorpus; scoring src/generators/melody.cpp:796 markovIntervalScore).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | AN main.cpp:1059 (only with the flag) | yes | backlog.r8_015.ac01 (tier_gate); cli.analyze_markov_compare (tier_gate: block present, absent without the flag) | Passed; Passed | help text main.cpp:241 "--markov-compare: add markovMotifComparison, each motif under the baseline and the song's own Markov model" | not checked by text | — |
| FR-002 | markov_compare.cpp:70 baseline = the markov_order1 corpus (catalog.cpp:170, used by the strategy at :351); project model trained on the melody without the motif's notes | yes | backlog.r8_015.ac01 (baseline sequences 5 and interval count; expected means from the formula) | Passed | — | — | — |
| FR-003 | markov_compare.cpp:62 degrees from the key tonic; :99 source notes/degrees | yes | backlog.r8_015.ac01 (notes rows; motif without notes → source degrees) | Passed | — | — | — |
| FR-004 | melody.cpp:796 (unigram first interval, add-one over shared vocabulary); tie < 0.05 bits markov_compare.cpp:45 | yes | backlog.r8_015.ac01 (means and seen shares to 6 decimals) | Passed | — | — | — |
| FR-005 | additive JSON only; no registry/metric change; offline | yes | cli.analyze (tier_gate); backlog.r8_015.ac01 | Passed | — | — | — |
| SC-001 | AN on planted song | yes | backlog.r8_015.ac01 (steps → baseline, leaps → project); cli.analyze_markov_compare (steps → baseline through the real binary) | Passed | — | — | — |
| SC-002 | default output unchanged | yes | cli.analyze (tier_gate); cli.analyze_markov_compare (no block without the flag) | Passed | — | — | — |

## Gaps
None.
