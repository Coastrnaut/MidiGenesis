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

## Round 3 update (review-round3-C15, 2026-12-03)

Rows 3, 5, 8, 9 and 16-17 above are superseded where they conflict with the rows below. The node now cites the
round-3 counted links; the Genchel and MuseGAN concessions stay in lit/C15.json C15-R1 argument_note (cut from the
node for length). Whole node file: 272 words (wc), <= 275; Experiments field restored per FR-011 (T020).

| # | Field | Statement | source_type | source_ref |
|---|-------|-----------|-------------|------------|
| 22 | Warrant | chord-relative measures computed on real symbolic melodies (Dai, MPB, NCT) | matrix | C15-R1 arxiv:2010.07518, doi:10.5334/tismir.357, doi:10.2197/ipsjjip.34.998 (direct, counted per review-round3-C15) |
| 23 | Warrant | R3 adds Richards | matrix | C15-R3 doi:10.30535/mto.22.1.3 (indirect, counted) |
| 24 | Qualifiers | Brazilian popular and film corpora | matrix | MPB Corpus (C15-R1); Richards (C15-R3) |
| 25 | Qualifiers | R3: generators among counted links | matrix | lit/C15.json C15-R3 revised_text (round 3) |
| 26 | Counterargument | chord-tone ratio is a proxy; ~11% NCTs; one fifth inflections, MAI 0.58-0.74; Reed | matrix + counterargument | C15-R1 NCT and MPB rows; C15-R1 contrary doi:10.30535/mto.28.2.6; review-round3-C15 argument_notes C15-R1 |
| 27 | Counterargument | 100% repetition control scored worse in listening (MeloForm) | counterargument | C15-R3 contrary arxiv:2208.14345 (POP909_lm, Sec 4.2-4.3, Table 1) |
| 28 | Edges | C01 proposed; C13 proposed, not reciprocated; C03, C17 confirmed; C02 to confirm | node | C01.md line 17 ("proposed: plan layer"); C13.md (no C15 edge); C03.md line 13; C17.md line 22; C02.md line 21 |

## Open items (moved out of the node)
- Red team RP-152 (lit/redteam-C15.json) pending; the node may not close until every finding is answered.
- Bogaard et al. 2025 (C15-R4), van Balen et al. 2013 (C15-R3) and Richards on C15-R2 are partial and not cited.
- C02 edge to C15 ("to confirm" in the C02 node) and the C13 reciprocal edge are left for the lead's map merge.
- Check: lead adversarial check pending.

## Red-team update (RP-152, 2026-12-03)

The node was rewritten to answer red team RP-152 (lit/redteam-C15.json). Whole node file: 270 words (wc), <= 275.
Rows below supersede earlier rows where they conflict. Support in Warrant cites counted links only; red-team merges
appear only in the Counterargument and are marked pending re-review.

| # | Field | Statement | source_type | source_ref |
|---|-------|-----------|-------------|------------|
| 29 | Final wording | guards, not quality scores; human-referenced bands; ranges one cue among several | matrix + red team | lit/C15.json revised_claim (wording_log RP-132, RP-152 proposed_claim_wording) |
| 30 | Warrant | R1 controllable half rests on Yeh and Choi; Dai, MPB, NCT measurability only | matrix | C15-R1 argument_note; RP-152 directness_disputes |
| 31 | Warrant | R2 recurrence verifiable against the plan | matrix | C15-R2 revised_text; Theme Transformer, MeloForm counted |
| 32 | Warrant | R3 generators differ in realising repetition | matrix + red team | C15-R3 revised_text (conceded); Jazz Transformer counted; Yin et al. contrary (pending) |
| 33 | Warrant | R4 ranges enforceable and partly predict segregation | matrix | C15-R4 revised_text; DeepBach, Fischer, McAdams counted |
| 34 | Qualifiers | label-dependent; recurrence not development; detection error; 30 s parity; timbre and attention | contrary | DeepChoir Sec 3.1; Theme Transformer Sec VIII-C; Wang et al. 2025 Table 4; Yin et al. Sec 6; Disbergen Exp. 2, Jhang abstract (pending) |
| 35 | Counterargument | DeepChoir r = 0.9, ratings fall past moderate setting | contrary | C15-R1 contrary doi:10.1109/icassp49357.2023.10096398 Sec 3.3, Fig. 6 (pending) |
| 36 | Counterargument | MeloForm 100% repetition control scored worse | counterargument | C15-R3 contrary arxiv:2208.14345 |
| 37 | Counterargument | objective metrics track judgement weakly (Ji) | contrary | C15-R1 contrary doi:10.1145/3597493 Sec 6 (pending) |
| 38 | Counterargument | Music Transformer matched imposed repetition without a plan (Yin) | contrary | C15-R3 contrary doi:10.1007/s10994-023-06309-w Sec 6 (pending) |
| 39 | Counterargument | MidiGenesis bands self-calibrated | repository | src/generators/genre_profiles.cpp attachPopularSongBands (MG-635 comment); search-log-C15.jsonl |

## Open items (red-team round)
- 12 entries merged from redteam-RP-152 and the DeepBach directness change (indirect -> direct) await the lead's re-review.
- Human-referenced per-style target bands and plan-referenced motif verification are proposals for engineering; research does not implement.
- Unread leads (no open access): Parncutt 2021, Koops et al. 2018, Tomasevic et al. 2021, Huron 1989.

## Round 4 update (review-round4-C15, 2026-12-03)

The independent re-review verified the red-team merges. The rows below supersede rows 32, 34, 35, 37 and 38 (kept above as history). The node no longer marks the merges as pending. Whole node file: 275 words (wc), six fields 266, <= 275.

| # | Field | Statement | source_type | source_ref |
|---|-------|-----------|-------------|------------|
| 40 | Qualifiers | timbre also matters ("attention" dropped: Disbergen Exp. 1 null uninformative by design; no read source) | contrary | C15-R4 contrary doi:10.3389/fnins.2018.00121 Exp. 2 (main effect driven by smallest timbre distance, none within attention conditions); Jhang abstract; review-round4-C15 claim_wording |
| 41 | Counterargument | DeepChoir ratings fell slightly past a moderate setting (untested, one study) | contrary | C15-R1 contrary doi:10.1109/icassp49357.2023.10096398 Sec 3.3, Fig. 6 (about 0.06 on 0.2-1; per-h means, no test); verified round 4 |
| 42 | Counterargument | a survey asserts objective metrics track judgement weakly (Ji) | contrary | C15-R1 contrary doi:10.1145/3597493 Sec 6.2 opening (p. 74), Sec 7.1 (p. 78), arXiv draft; narrative assertion; verified round 4 |
| 43 | Counterargument | Music Transformer matched imposed repetition without a plan (Yin; 30 s, string quartet) | contrary | C15-R3 contrary doi:10.1007/s10994-023-06309-w outcome #2 (BF10 0.11; CSQ), Sec 6, note 23; verified round 4 |
| 44 | Counterargument | re-review outcome: DeepChoir, Wang, Yin verified; Chen, Popescu not counted | review | review-round4-C15 links and contrary_reviews; C15-R3 links doi:10.1109/mmrp.2019.00022, doi:10.1038/s41598-021-82629-y (partial) |
| 45 | Warrant | R3 generators differ in realising repetition (status narrowed) | matrix + red team | C15-R3 revised_text; Jazz Transformer counted; Yin contrary verified (MusicVAE and CoRe fell short, Music Transformer parity) |
| 46 | Experiments | X6 is a construct check of exact recurrence only | experiment | experiments.md X6; review-round4-C15 node_review (4-gram motif_recurrence reacts to pitch shuffles; not planned-motif verification) |
| 47 | Warrant | R4 DeepBach direct accepted (enforcement by construction, not a measurement) | matrix | C15-R4 link arxiv:1612.01010 review_status round 4 |

## Open items (round 4)
- Re-review of the RP-152 merges is done (review-round4-C15). The round-4 corrections in lit/C15.json await the lead's next review.
- Human-referenced per-style target bands and verification of realised notes against the planned motif (longform.theme_recurrence checks tag presence only) are proposals for engineering; research does not implement.
- Unread leads (no open access): Parncutt 2021, Koops et al. 2018, Tomasevic et al. 2021, Huron 1989 (sought round 4: publisher PDF HTTP 403).
- claim-evidence-matrix.csv is stale (review-round4-C15); regenerating it is the lead's integrate.py step.

## Round 5 update (review-round5-C15, 2026-12-03)

Whole node file: 275 words (wc), six fields 266. Rows below supersede rows 39 and 44 where they conflict.

| # | Field | Statement | source_type | source_ref |
|---|-------|-----------|-------------|------------|
| 48 | Counterargument | MidiGenesis bands are self-calibrated, so checks show consistency with the engine's own output, not human practice | repository | src/generators/genre_profiles.cpp 55-84 (pop chord_tone_ratio 0.81-0.97); review-round5-C15 node_review |
| 49 | Qualifiers | transformed-occurrence counts carry detection error (MidiGenesis: exact forms) | contrary + repository | Wang et al. 2025 Table 4 (C15-R2 contrary); src/composer/album_metrics.cpp findMotif (MG-630: prime, inversion, retrograde, retrograde inversion; exact intervals; no error reported) |
| 50 | (removed from node) | re-review outcome: DeepChoir, Wang, Yin verified; Chen, Popescu not counted | review | review-round4-C15 and review-round5-C15 (moved here from the node as bookkeeping) |
| 51 | (claim-level response) | no human reference uses the same measure as harmony.chord_tone_ratio (on-beat notes of all pitched parts); Choi melody notes; NCT all voices | repository | src/analysis/analysis.cpp 244-271; lit/C15.json redteam_response.strongest_counterargument (review-round5 proposed_r1_band_response) |

## Open items (round 5)
- All C15 redteam_response items now carry an answer_type (per-reason and claim-level).
- The proposals for engineering are unchanged: human-referenced per-style bands computed with the same measure, and detection of varied or ornamented motif occurrences with a reported error.
- claim-evidence-matrix.csv is still stale; regenerating it is the lead's integrate.py step.

## Current node counterargument (SC-003 refresh, 2026-12-03)

Design-file refresh to match delivery: every statement of the Counterargument field as it now stands in
`docs/lab/paper/argument-nodes/C15.md` (red-team version, after review rounds 4-6) is traced below. These rows
supersede rows 12-17, 26-27, 35-39, 41-43 and 48 for the Counterargument field; the earlier rows stay as history.
0 untraced statements in the field.

| # | Field | Statement | source_type | source_ref |
|---|-------|-----------|-------------|------------|
| 52 | Counterargument | Red team: the measures are not monotone in merit | red team | lit/redteam-C15.json (RP-152) strongest_counterargument; lit/C15.json redteam_response.strongest_counterargument (answer_type c) |
| 53 | Counterargument | DeepChoir moved chord-tone measures (r = 0.9) while ratings fell slightly past a moderate setting (untested, one study) | contrary | C15-R1 contrary doi:10.1109/icassp49357.2023.10096398 Sec 3.3, Fig. 6 (about 0.06 on 0.2-1; per-h means, no test); verified review-round4-C15; lit/C15.json claim_level CL-01 |
| 54 | Counterargument | MeloForm's 100% repetition control scored worse | counterargument | C15-R3 contrary arxiv:2208.14345 (POP909_lm, Sec 4.2-4.3, Table 1) |
| 55 | Counterargument | a survey asserts objective metrics track judgement weakly (Ji) | contrary | C15-R1 contrary doi:10.1145/3597493 Sec 6.2 opening (p. 74), Sec 7.1 (p. 78); narrative assertion; verified review-round4-C15 |
| 56 | Counterargument | Music Transformer matched imposed repetition without a plan (Yin; 30 s, string quartet) | contrary | C15-R3 contrary doi:10.1007/s10994-023-06309-w outcome #2 (BF10 0.11; CSQ), Sec 6, note 23; verified review-round4-C15 |
| 57 | Counterargument | Conceded: checks are guards needing human-referenced bands | red team | lit/C15.json revised_claim and redteam_response.strongest_counterargument ("guards, not quality scores ... human-referenced bands per style") |
| 58 | Counterargument | MidiGenesis's bands are self-calibrated, so checks show consistency with the engine's output, not human practice | repository + review | src/generators/genre_profiles.cpp attachPopularSongBands (MG-635; pop chord_tone_ratio 0.81-0.97); review-round5-C15 node_review; review-round6-C15 node_review ("checks show consistency with the engine's own output, not human practice" accepted) |

## Joining clause (RP-002 FR-002, checklist review 2026-12-03)

| # | Field | Statement | source_type | source_ref |
|---|-------|-----------|-------------|------------|
| 59 | Warrant | Jointly: R1-R3, controllable, checkable melody structure; R4, part separation | matrix | lit/C15.json revised_claim (two parts: melody-structure measures controllable and checkable; ranges make separation checkable); C15-R1..R3 revised_text (computed and steered; verified against the plan; repetition measurable, MeloForm control), C15-R4 revised_text |
| 60 | Warrant | R3 reworded "repetition is measurable, its realisation generator-dependent" (was "measurable while generators differ in realising it"; same content) | matrix | C15-R3 revised_text and argument_note ("whether a generator lacks it is model-specific") |
| 61 | Qualifiers | "timbre also matters" removed for length; the Claim keeps "one segregation cue among several" | matrix | C15-R4 revised_text ("alongside timbre"); node Claim |

Six fields 272 -> 275 words (whitespace tokens of the six bulleted fields with bold labels; heading and Check excluded).

## Joining-clause review (independent reviewer, 2026-12-03)

| # | Field | Statement | Source class | Source |
|---|---|---|---|---|
| 62 | Warrant | "Jointly, R1-R3 make melody structure, R4 part separation, checkable." replaces row 59's telegraphic clause (same 9 words) | matrix | lit/C15.json revised_claim ("controllable and checkable"; ranges "checkable"); C15-R3 revised_text supports measurability, not control, so the joint statement keeps checkability; control stays in R1 ("computed and steered") and R2 ("conditioning raises recurrence") |

Six fields 275 -> 275 words (RP-002 rule).
