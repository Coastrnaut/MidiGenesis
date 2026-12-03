# Trace: argument node C15 (RP-132)

The table traces each factual statement in `docs/lab/paper/argument-nodes/C15.md` to its source. Sources are
`claim-evidence-matrix.csv` rows (counted=True for C15), the C15 entry of `counterarguments.md` and its contrary
items, `experiments.md`, and other claim nodes for edges. Matrix rows are read as of the RP-094..RP-097
implementation date (2026-12-03), and the merged links are not counted. 0 untraced rows.

| # | Field | Statement | source_type | source_ref |
|---|-------|-----------|-------------|------------|
| 1 | Final wording | measures controllable and checkable; ranges make separation and crossing checkable; not shown to improve music or reduce collisions | matrix | lit/C15.json revised_claim (wording bound); C15-R1..R4 counted rows |
| 2 | Warrant | chord-relative measures computed on generated melodies | matrix | C15-R1 doi:10.1080/09298215.2021.1873392 (Yeh, direct), doi:10.1109/access.2021.3065831 (Choi, direct) |
| 3 | Warrant | Dai (chord-relative melody structure in a corpus) | matrix | C15-R1 arxiv:2010.07518 (indirect, counted) |
| 4 | Warrant | conditioning raises measurable theme recurrence | matrix | C15-R2 doi:10.1109/tmm.2022.3161851 (Theme Transformer), arxiv:2208.14345 (MeloForm), ismir:2013-161 (SIARCT-CFP: detection) |
| 5 | Warrant | repetition structure measurable; one generator lacked it | matrix | C15-R3 arxiv:2010.07518 (Dai), arxiv:2208.14345 (MeloForm), arxiv:2008.01307 (Jazz Transformer) |
| 6 | Warrant | ranges enforceable; separation affects segregation | matrix | C15-R4 arxiv:1612.01010 (DeepBach), doi:10.1525/mp.2021.38.5.473 (Fischer), doi:10.30535/mto.28.3.6 (McAdams) |
| 7 | Qualifiers | human-referenced ranges, not maxima | counterargument | counterarguments.md C15: C15-R1 contrary Yeh and MuseGAN bearings |
| 8 | Qualifiers | Western pop, jazz, classical corpora | matrix | lit/C15.json `gaps` (scope of the counted links' corpora) |
| 9 | Qualifiers | R3: one generator family | matrix | review-round2 C15-R3 argument-note caveat; C15-R3 arxiv:2008.01307 limitations |
| 10 | Qualifiers | R4: orchestral, one-lab perception | matrix | C15-R4 Fischer and McAdams rows; lit/C15.json `gaps` |
| 11 | Qualifiers | listening tests concern cited systems | matrix | lit/C15.json revised_claim, last sentence |
| 12 | Counterargument | circularity; good melodies depart from chords and literal repetition | counterargument | counterarguments.md C15 "Strongest counterargument" |
| 13 | Counterargument | maximal chord fit sounded conservative (Yeh) | counterargument | counterarguments.md C15-R1 contrary, Yeh Sec 5.2, Table 1 |
| 14 | Counterargument | coupling overshot human values (MuseGAN) | counterargument | counterarguments.md C15-R1 contrary, MuseGAN Tables 1-2 |
| 15 | Counterargument | themes recurred undeveloped (Theme Transformer) | counterargument | counterarguments.md C15-R2 contrary, Theme Transformer Sec VIII-C |
| 16 | Counterargument | chord inputs did not uniformly improve pitch-statistic fit (Genchel) | counterargument | counterarguments.md C15 "Missed by worker" item, arxiv:1907.05208 Table 4 and Fig. 4 |
| 17 | Counterargument | output can miss the plan (Jazz Transformer) | counterargument | counterarguments.md C15-R3 contrary, Jazz Transformer Table 2 |
| 18 | Experiments | X6: shuffle lowered chord-tone ratio 24/24, motif recurrence 24/24, phrase development 19/24; invariant to tempo, velocity, transposition | experiment | experiments.md X6 table |
| 19 | Experiments | X7: chord-tone ratio one of five near-uncorrelated objectives | experiment | experiments.md X7 (median abs rho <= 0.22; chord-tone ratio vs groove consistency -0.22) |
| 20 | Experiments | no experiment varies a chord or motif plan | experiment | experiments.md X1-X7 designs (none manipulates a harmony or motif plan) |
| 21 | Experiments | X1-X5 test determinism, adherence, parameters, edits, roundtrip | experiment | experiments.md X1, X2, X3, X4, X5 headings |
| 22 | Edges | depends on C01 (plan layers), confirmed | matrix | argument-nodes/C01.md Edges: "supports C15-C18 (confirmed: each relies on a plan layer)" |
| 23 | Edges | depends on C03 (engines realise), confirmed | matrix | argument-nodes/C03.md Edges: "supports C15, C16, C18" |
| 24 | Edges | qualified by C13 (diagnostics) | matrix | lit/C13.json revised_claim (metrics are diagnostics); experiments.md X6 "construct checks only" |
| 25 | Edges | supports C17 (repetition measures) | matrix | lit/C17.json revised_claim (weak long-range structure, measurable recurrence); C15-R3 counted rows; no C17 to C15 edge, so not circular |
| 26 | Edges | no C14 edge (ranking, not control) | matrix | lit/C14.json revised_claim (Pareto vs single score for ranking candidates) |

Edge check: the P1 to P2 provisional edge in argument-map.md is confirmed for C01 and C03. The C02 node's "supports
C15, to confirm" is left for the lead's map merge (listed under Open items). Relations used: depends on, qualifies,
supports. There is no reverse edge, so there is no circular support.
