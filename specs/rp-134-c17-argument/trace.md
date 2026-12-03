# Trace: RP-134 (C17 node) statements

| node statement | source | counted / pending re-review |
|---|---|---|
| Claim: plans give checkable targets (section order, recurrence, cadences, tension) | lit/C17.json revised_claim and R1-R4 revised_text | counted |
| Claim: LLM-authored section plans and brief adherence untested | lit/C17.json gaps; R1 no_direct_search (RP-102) | counted (absence; TOMI, M6(GPT)3 deferred) |
| Warrant R1: local generators lose long-range repetition | Jazz Transformer (doi:10.5281/zenodo.4245389, Sec 6, Table 2); Dai et al. 2022 (arxiv:2209.00182, Sec 4.1.1); Theme Transformer (Sec VII-B) | counted |
| Warrant R2: repeated sections dominate popular songs and are salient | Dai et al. 2020 (arxiv:2010.07518, Sec 4.1); Van Balen et al. 2015 (doi:10.5281/zenodo.1415037) | counted |
| Warrant R3: seams generated from both neighbours and checked | Chang et al. (arxiv:2108.05064); Pati et al. (arxiv:1907.01164); Dai et al. 2020 Sec 5 | counted |
| Warrant R4: tension as per-section target | MorpheuS (doi:10.1109/taffc.2017.2737984); Guo et al. 2020 (arxiv:2010.06230); Ebrahimzadeh et al. (arxiv:2511.19342) | counted |
| Qualifier: R1 no counted direct link, plan evidence phrase-scale | claim-evidence-matrix.csv (R1 all indirect); StructureNet 16 measures | counted; StructureNet pending |
| Qualifier: R2 correlational | R2 argument_note; Van Balen 2015 limitations | counted |
| Qualifier: cadences optional/style-relative, boundaries ambiguous | Temperley (41% none), Nobile (post-1991), de Clercq | pending re-review (not relied on alone: Pati null result is counted) |
| Qualifier: two-sided inpainting not preferred by listeners | Pati et al. Sec 4.6, Fig. 9 | counted |
| Qualifier: R4 tonal tension only, approximately separable at short lengths, two of three from one group | Ebrahimzadeh Sec 5.1 Table 1 (0.88 to 0.62; 0.85 at 8 bars, 0.62 at 16); Music FaderNets contrary; MorpheuS and Guo (Herremans group) | counted |
| Qualifier: plan-shaped metrics risk circularity | counterarguments.md C17 | register |
| Counterargument: Museformer best listener structure scores at full-song length without plans | counterarguments.md C17-R1 contrary (arxiv:2210.10349 Sec 4.2, Tables 1-3) | contrary (round 2) |
| Counterargument: NotaGen nears human preference | doi:10.24963/ijcai.2025/1134 Sec 4.3, Fig. 4 (41.7 vs 50.0) | pending re-review (marked) |
| Response: conceded for trained models; rebutted in scope for general-purpose LLMs | research D4; Museformer, Music Transformer, Yin et al. contraries | reasoning, no new fact |
| Experiments: X2 ceiling; 77.8 s for 180 s | experiments.md X2 | experiment |
| Experiments: X3 energy weak | experiments.md X3 | experiment |
| Experiments: X6 motif_recurrence fell in 24/24 shuffles | experiments.md X6 table | experiment |
| Experiments: X1 72/72, 60/60 | experiments.md X1; C01 node | experiment |
| Edges: C01, C03 (MorpheuS shared), C02 (shared Dai 2022, Museformer, Yin et al.), C15, C13, C18, C16 | C01.md, C02.md, C03.md, C15.md nodes; lit/C02.json work keys; research D6 | proposed |
| Round 3 Claim: recurrence (local generation does not reliably produce) + boundary and tonal-tension targets; "section order" dropped | C17-R1 counted links (Jazz Transformer, Dai 2022, Theme Transformer, StructureNet); R3, R4 counted links; lit/C17.json revised_claim aligned | review-round3-C17.json node_review 1 |
| Round 3 Warrant: phrase-scale restore (StructureNet); repetition correlates with recognisability (Van Balen 2015); tonal and harmonic conventions (Dai 2020/2021, Temperley, Nobile) | lit/C17.json R1-R4 argument_notes | review-round3-C17.json |
| Round 3 Qualifiers: repeats up to 4 bars; a quarter of boundaries disputed (de Clercq citing Smith 0.769); Pati et al.'s inpainting not preferred; partial links named | StructureNet limitations; de Clercq contrary; Pati link; partial verdicts | node_review 2 |
| Round 3 Counterargument: NotaGen 41.7% vs 50.0%, no test, coherence not separate; Museformer engineered structural prior; LLM rebuttal argued | NotaGen contrary (C17-R1); Museformer contrary; review argument_notes R1 | node_review 3 |
| Round 3 Experiments: X2 structured-arm duration unscored; prose arm within ±10% in 72/72; X1 dropped for length | experiments.md X2 lines 48, 58-59 | node_review 4 |
| Round 3 Edges: justified by logical relation; shared sources listed as dependence, not support | C02/C03 nodes; lit/C02.json work keys | node_review 5 |
| Round 3 word count: six fields 269 (labels included; heading, Open items, Check excluded) | node file | SC-003 |
| Red team: Claim narrowed (architectures and explicit-repeat representations; recurrence within bounds; adherence untested) | lit/C17.json revised_claim (red-team wording adapted) | redteam-C17.json proposed_claim_wording |
| Red team: Counterargument TOMI ILS 0.16/0.10/0.09 vs 0.16/0.22/0.48; Museformer; Suri 24-39% | TOMI, Museformer, Suri contrary entries (C17-R1) | redteam-C17.json strongest_counterargument |
| Red team: qualifiers per narrowed R1-R4; six fields 273 words | lit/C17.json R1-R4 revised_text | SC-003 |

## Code alignment (2026-12-03, paper-code-mismatches)

| Field | Statement | Source |
|---|---|---|
| Qualifiers R4 | no engine realises our TENSION | lit/C17.json C17-R4 argument_note and gaps (code alignment 2026-12-03; src/mgl/compiler.cpp:693) |

## Review round 6 (2026-12-03, review-round6-C17.json)

| Field | Statement | Source |
|---|---|---|
| Qualifiers R4 | no engine realises our TENSION | lit/C17.json C17-R4 argument_note and gaps: no engine reads TENSION; the compose-request projection reports it lossy (src/mgl/compiler.cpp:693); the direct compile only stores it (src/mgl/arrangement.cpp:332); origin/main a3408665 |
