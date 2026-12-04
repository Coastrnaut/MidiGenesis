# Trace: C20 argument node (RP-137)

Node: `docs/lab/paper/argument-nodes/C20.md`, written 2026-12-03 after RP-114..RP-117 were implemented. The six fields
total 271 words (Phase B) (heading and Check line excluded; limit 275).

Rewritten 2026-12-03 (T019, red team RP-157): the six fields total 275 words (heading and Check line excluded;
limit 275).

Revised 2026-12-03 (Phase 9, review-round3-C20): 267 words by this file's count (bold labels counted, heading and Check
line excluded; the reviewer's count of the previous version was 275 where this count gives 269, so about 273 by theirs).

## Statement trace

| # | Field | Statement | Source |
|---|---|---|---|
| 1 | Claim | Deterministic path re-executable and inspectable; LLM results recorded, not reproducible; repetition is not replication, robustness or correctness | lit/C20.json `revised_claim` (RP-157 wording, cross-machine as proposal); "hybrid" not used (FR-016) |
| 2 | Warrant | R1: pinning removes one measured failure class; most shared code still failed | matrix C20-R1 counted: Trisovic2022a, Pimentel2021understanding, Samuel2024computational (direct), Malka et al. 2025 (indirect; counted per review-round3-C20); headline rates in C20-R1 argument_note rev 4 |
| 3 | Warrant | R2: fixed interface removes implementation confounds; effects need repeated seeds (Henderson) and hold within the interface | C20-R2 counted: Raffel2014mireval, Musgrave2020a (removal half), mirdata and Six et al. 2018 (confound half; counted per review-round3-C20); "repeated seeds" from C20-R2 contrary doi:10.48550/arxiv.1709.06560 (Henderson); C20-R2 revised_text (RP-157) |
| 4 | Warrant | R3: negatives delimit only what the test could detect | C20-R3 counted: Dacrema2019are, Melis2018on, Musgrave2020a (counted once in the claim), Sturm GTZAN arXiv 1306.1461 (preprint, counted per review-round3-C20); the design condition is from C20-R3 contrary doi:10.48550/arxiv.2305.04587 (Pawel et al.) |
| 5 | Warrant | R4: recorded code and settings make inspection possible, not practised | C20-R4 counted: Pineau2021improving (direct), Raff2019a (indirect), Six et al. 2018 (direct); also counted Raji2020closing, Urbano et al., Boutard and Guastavino (indirect, not named for words); C20-R4 revised_text (RP-157) |
| 6 | Qualifiers | Compiler, library, seed variance remain | C20-R1 contrary doi:10.48550/arxiv.2204.07610 (Gundersen 2022, review, indirect) and doi:10.1145/3510003.3510163 (Chen et al. ICSE 2022, direct); both verified by review-round3-C20 |
| 7 | Qualifiers | Documentation often incomplete | C20-R4 contrary doi:10.1038/s42256-024-00857-z (Liang, verified by review-round3-C20) |
| 8 | Qualifiers | R3, R4 conceded | lit/C20.json C20-R3/R4 status "conceded"; "RP-157 merges pending re-review" removed after review-round3-C20 |
| 9 | Counterargument | Reproducible only where nothing of research interest happens | lit/redteam-C20.json strongest_counterargument; lit/C20.json counterargument |
| 10 | Counterargument | LLM outputs differ at temperature 0; hosted versions drift | C20-R1 contrary doi:10.1145/3697010 (Ouyang), arxiv:2408.04667 (Atil, preprint), doi:10.1162/99608f92.5317da47 (Chen-Zaharia-Zou) |
| 11 | Counterargument | Cross-machine repeatability unmeasured | experiments.md X1 Scope bullet; manuscript.md limitations ("Not cross-machine") |
| 12 | Counterargument | Re-execution is not correctness | C20-R4 contrary doi:10.1016/j.patter.2023.100804 (Kapoor-Narayanan; civil-war reproductions; verified by review-round3-C20) |
| 13 | Response | Re-runnable realisation and scoring path (one machine, one build) | experiments.md X1 (byte-identical generate 72/72 and MGL compile 60/60 on research-authored fixtures and prose briefs, one machine, fixed build); lit/C20.json counterargument (scoped per review-round3-C20); the earlier "LLM-run differences are not realisation artefacts" was dropped as beyond X1 |
| 14 | Experiments | X1 72/72 and 60/60, scope (the "cross-machine and cross-compiler proposed" clause was dropped for words on 2026-12-03; cross-machine stays in row 11) | experiments.md X1 (Scope bullet); manuscript.md future work items 7 and 9 |
| 15 | Experiments | X5 re-captured warnings corrected an explanation | experiments.md X5 post hoc; deviations.md item 14 |
| 16 | Experiments | X7 composite top 3 at a random ranking's rate | experiments.md X7 Interpretation; deviations.md item 16 |
| 17 | Experiments | X4 harness postdates its run; X6/X7 unlogged runs; no outsider regeneration | deviations.md items 8 and 9; artifact-manifest.json (X4 command pending); C20-R4 redteam_response must_answer |
| 18 | Edges | Depends on C01 (its repeatability and X1); flagged: C01 names no C20 edge | argument-nodes/C01.md Experiments ("X1 ... bears on C20") and Open items ("Proposals: C20 (repeatability, old R3, X1)"); C01 Edges field lists no C20 edge (checklist review 2026-12-03) |
| 19 | Edges | Supports C03 | argument-nodes/C03.md Edges (C03 depends on C20) |
| 20 | Edges | Supported by C09 for auditability only | argument-nodes/C09.md Edges |
| 21 | Edges | Supports C11-R1, qualifies C11 | argument-nodes/C11.md Edges |
| 22 | Edges | Related to C19 (provenance) | argument-nodes/C19.md Edges |
| 23 | Edges | Related to C14 via X7 (reciprocated) | experiments.md X7; argument-nodes/C14.md Edges ("relates to C20 (X7 negative)"; checked 2026-12-03) |
| 24 | Edges | P4 with C07, C08, C09 | argument-map.md P4 row (the confirmation rests on it); C07.md, C08.md Edges; C09.md does not name P4 (it states C09 supports C20 auditability) |

There are 0 untraced factual statements.

## Departures from the plan (research.md D5/D6)

- Edge to C01: planned as "depends on C01". C01's node instead hands its repeatability statement and X1 to C20, so the
  edge reads "takes over C01's repeatability statement". Superseded 2026-12-03 (checklist review): the edge reads "depends on C01", as
  planned, because "takes over" is not an allowed relation.
- Edge to C11: planned as "qualifies C11". C11's node says C20 supports C11-R1 and qualifies C11, so both are stated.
- C14: no reciprocal mention exists, so the edge is flagged for the lead. Superseded 2026-12-03: C14 now states "relates to C20 (X7 negative)", so the edge is reciprocated.
- C03: its relation is clear (C03 depends on C20), so it is confirmed rather than flagged.
- Counterargument: the register's lead entry is kept. Two newly merged contrary works (RP-116) are added to it as
  provisional.
- T019 (RP-157): the counterargument is replaced by the red team's strongest counterargument (it defeats more reasons than
  the register's lead entry); "Musgrave counted once" moved from the node to row 4 here to meet the word limit.
- T020: edge justifications are kept in rows 18-24 (the node is at the 275-word limit); the node names the relation of
  each edge and its confirmed/flagged status. This needs the lead's acceptance (SC-006).

## Red-team answer table (RP-157)

One row per finding in lit/redteam-C20.json; details in the `redteam_response` fields of lit/C20.json.

| Finding id | Finding | Answer type | Applied in |
|---|---|---|---|
| C20-R1-01 | missed contrary: Gundersen et al. 2022 (arXiv 2204.07610), implementation factors under pinned software | c (concede) | C20-R1: merged contrary (redteam-RP-157, revision 3, awaiting re-review); revised_text and argument_note |
| C20-R1-02 | missed contrary: Rahman 2026 (rs-11098237), identical seeded runs differ by 0.0265, more than the 0.0113 ef... | c (concede) | C20-R1: merged contrary, weight illustrative; note sentence 3 |
| C20-R1-03 | missed contrary: Pham et al. 2020 (ASE), fixed-seed DL variance; lead only, no OA copy | c (concede) | C20-R1: screening row (excluded: no OA copy); covered by the Gundersen 2022 entry |
| C20-R1-04 | cherry picking: rebuild links (Malka 2025; Lamb and Zacchiroli) presented as support without their residual... | c (concede) | C20-R1: argument_note sentence 2 |
| C20-R1-05 | cherry picking: Pimentel et al. (4.9-15% reproduced) and Samuel and Mietchen (879 of 10,388) headline rates... | c (concede) | C20-R1: argument_note sentence 1 |
| C20-R1-06 | overstated link: Gundersen and Kjensmo 2018 (documentation rates) does not bear on dependency failures; bel... | d (drop/move) | C20-R1: moved to C20-R4 links (moved_from C20-R1, revision 3, awaiting re-review) |
| C20-R1-07 | overstated link: Boettiger 2015 is a perspective, not a measurement | d (drop/move) | C20-R1: count_status on the link |
| C20-R1-08 | directness: Malka 2025 and Lamb and Zacchiroli 2022 direct for builds, indirect for research results | c (concede) | C20-R1: argument_note sentence 2 |
| C20-R1-09 | directness: no R1 link concerns symbolic-music generation or a seeded procedural engine | c (concede) | C20-R1: stated in redteam_response; gaps unchanged (no music-generation reproducibility study found) |
| C20-R1-10 | base rate: 188 works screened, 10 opposes, 10 supports, 27 mixed; the paper's support comes from the depend... | c (concede) | C20-R1: four contrary merges; note rewritten |
| C20-R1-11 | verdict: narrow | b (narrow) | C20-R1: revised_text; wording_log entry citing RP-157 |
| C20-R1-12 | proposed wording (final sentence: MidiGenesis reports its own cross-run and cross-machine output hashes) | b (narrow) | C20-R1: revised_text |
| C20-R1-13 | must answer: show by measurement that the seeded offline path is bitwise repeatable across runs, machines a... | c (concede) | C20-R1: revised_text and note; proposed experiment listed |
| C20-R2-01 | missed contrary: Biderman et al. 2024, prompt-style swings > 20% and best style varies by model | c (concede) | C20-R2: merged contrary (redteam-RP-157, revision 3, awaiting re-review); revised_text |
| C20-R2-02 | missed contrary: Engstrom et al. 2020, code-level optimisations explain most of PPO's gain | c (concede) | C20-R2: merged contrary; note sentence 3 |
| C20-R2-03 | missed contrary: Dehghani et al. 2021, 6 distinct top-1 models across 70 task subsets | b (narrow) | C20-R2: merged contrary; revised_text narrowed |
| C20-R2-04 | missed contrary: Henderson et al. 2018, identical settings with different seed groups differ significantly | c (concede) | C20-R2: merged contrary; revised_text and note |
| C20-R2-05 | missed contrary: Bouthillier et al. 2021 bears on R2 (single-run swaps confounded by data and seed variance) | c (concede) | C20-R2: merged contrary |
| C20-R2-06 | missed contrary: Sturm 2014 "horse" (IEEE TMM), lead only, no OA copy | c (concede) | C20-R2: screening row (excluded: no OA copy) |
| C20-R2-07 | cherry picking: the only contrary entry (mir_eval Sec 5) was taken from a supporting link; no external oppo... | c (concede) | C20-R2: five merges |
| C20-R2-08 | overstated link: mir_eval "removes implementation-dependent score differences" | b (narrow) | C20-R2: argument_note sentence 1 |
| C20-R2-09 | overstated link: MARBLE remains partial and must not be counted | c (concede) | C20-R2: argument_note sentence 2 |
| C20-R2-10 | directness: Musgrave et al. 2020 is computer vision, not music | c (concede) | C20-R2: argument_note sentence 1 |
| C20-R2-11 | base rate: 187 screened, 8 opposes, 5 supports, 17 mixed; 2 countable links against 1 contrary taken from a... | c (concede) | C20-R2: merges; revised_text |
| C20-R2-12 | verdict: narrow | b (narrow) | C20-R2: revised_text; wording_log entry citing RP-157 |
| C20-R2-13 | proposed wording | b (narrow) | C20-R2: revised_text |
| C20-R2-14 | must answer: how does the platform separate a swapped component's effect from seed and data variance and fr... | c (concede) | C20-R2: conceded in note; proposed experiment listed |
| C20-R3-01 | missed contrary: Pawel et al. 2023, equivalence established in 4 of 15 null pairs, 1 of 15 by Bayes factor | c (concede) | C20-R3: merged contrary (redteam-RP-157, revision 3, awaiting re-review); revised_text |
| C20-R3-02 | missed contrary: Henderson et al. 2018, few-trial results unreliable | c (concede) | C20-R3: merged contrary |
| C20-R3-03 | missed contrary: Aczel et al. 2018 (lead only, OA PDF not obtained) | c (concede) | C20-R3: screening row (excluded: no OA copy) |
| C20-R3-04 | missed contrary: Lakens 2017, equivalence tests primer (lead for the method) | c (concede) | C20-R3: screening row (excluded: method reference, not evidence); revised_text |
| C20-R3-05 | cherry picking: all supporting links are large negative re-evaluations, the favourable subset; none is an u... | c (concede) | C20-R3: argument_note; revised_text; status conceded |
| C20-R3-06 | cherry picking: the contrary entries (Serra-Garcia and Gneezy; von Hippel) address uptake, not informativen... | c (concede) | C20-R3: three merges; argument_note sentences 2-3 |
| C20-R3-07 | overstated link: Clark et al. 2023 shows the field reacts, not that negative findings delimit hypotheses | b (narrow) | C20-R3: argument_note sentence 3 |
| C20-R3-08 | directness: Clark 2023 and both contrary entries are psychology/economics citation studies: indirect | c (concede) | C20-R3: argument_note sentence 3 |
| C20-R3-09 | base rate: 185 screened, 16 opposes (statistical), 17 supports (mostly normative), 20 mixed; "stands" not s... | c (concede) | C20-R3: status; revised_text; merges |
| C20-R3-10 | verdict: concede | c (concede) | C20-R3: status conceded; wording_log entry citing RP-157 |
| C20-R3-11 | proposed wording | b (narrow) | C20-R3: revised_text |
| C20-R3-12 | must answer: for MG-286 (H2 contradiction), what configuration range or effect size is ruled out, and over ... | c (concede) | C20-R3: stated; proposed: preregistered equivalence margins and the holdout run |
| C20-R3-13 | must answer: MG-287 metric validity, what is ruled out and over how many runs? | c (concede) | C20-R3: stated; proposed: power analysis and graded perturbations (manuscript future work) |
| C20-R3-14 | must answer: Qwen tool-loop failures, what is ruled out and over how many runs? | c (concede) | C20-R3: stated; proposed: repeated runs per setting with intervals |
| C20-R3-15 | must answer: P1a refusals, what is ruled out and over how many runs? | c (concede) | C20-R3: stated; proposed: a preregistered refusal-rate run with repeated briefs after EP-25 |
| C20-R4-01 | missed contrary: Liang et al. 2024, evaluation and limitations sections filled in 15.4% and 17.4% of 32,111... | c (concede) | C20-R4: merged contrary (redteam-RP-157, revision 3, awaiting re-review); revised_text |
| C20-R4-02 | missed contrary: Kapoor and Narayanan 2023, errors in 329 papers across 17 fields, not detectable by readin... | c (concede) | C20-R4: merged contrary; note sentence 3 |
| C20-R4-03 | missed contrary: Raff and Farris 2023 (weak, position paper) | d (drop/move) | C20-R4: merged as weak contrary, then dropped in round 3 (position paper; attributed finding is Raff 2019 Sec 3.2); screening row exclude |
| C20-R4-04 | missed contrary: Stodden et al. 2018 (journal policy vs actual reproducibility), OA copy blocked; lead only | c (concede) | C20-R4: screening row (excluded: no OA copy) |
| C20-R4-05 | missed contrary: Gabelica et al. 2022 (data-sharing statements not honoured), not OA; lead only | c (concede) | C20-R4: screening row (excluded: not OA) |
| C20-R4-06 | cherry picking: Pineau et al. cited for code usefulness; these are reviewer self-reports from the 40% of su... | c (concede) | C20-R4: argument_note sentence 1 |
| C20-R4-07 | cherry picking: Raji et al. 2020 and Simmhan et al. 2005 are a framework and a survey, not measurements of ... | c (concede) | C20-R4: argument_note sentence 1 |
| C20-R4-08 | overstated: "code, settings and recorded trails let outsiders inspect how results were produced"; add "can"... | b (narrow) | C20-R4: argument_note sentences 3-4; revised_text |
| C20-R4-09 | directness: Simmhan 2005 and Raji 2020 framework-level, indirect | c (concede) | C20-R4: argument_note sentence 1 |
| C20-R4-10 | base rate: 192 screened, 20 opposes (documentation gaps, compliance), 13 supports (provenance capability), ... | c (concede) | C20-R4: merges; status |
| C20-R4-11 | verdict: concede | c (concede) | C20-R4: status conceded; wording_log entry citing RP-157 |
| C20-R4-12 | proposed wording | b (narrow) | C20-R4: revised_text |
| C20-R4-13 | placement: Gundersen and Kjensmo 2018 moved from C20-R1 by RP-114 (red team R1 overstated_links) | c (concede) | C20-R4: moved from links to contrary in round 3 (documentation gap), source_url added |
| C20-R4-14 | must answer: what fraction of the reported results can an outsider regenerate from the released artifacts a... | c (concede) | C20-R4: conceded in note sentence 4; proposed experiment listed |
| CL-01 | claim_verdict: narrow (no cross-machine measurement; R2 lacks variance and interaction condition; R3 and R4... | b (narrow) | claim: revised_claim; reasons; argument node; node |
| CL-02 | strongest_counterargument: reproducible exactly where nothing of research interest happens | c (concede) | claim: counterargument field rewritten; node counterargument field; node |
| CL-03 | proposed_claim_wording ("we report measured cross-run and cross-machine output hashes") | b (narrow) | claim: revised_claim; node |
| CL-04 | claim_level_evidence: Ouyang et al. 2025 (temperature 0 not deterministic) | c (concede) | claim: merged (redteam-RP-157, awaiting re-review); node |
| CL-05 | claim_level_evidence: Chen, Zaharia and Zou 2024 (hosted version drift) | c (concede) | claim: merged (redteam-RP-157, awaiting re-review); node |
| CL-06 | claim_level_evidence: Atil et al. (already a contrary) | c (concede) | claim: none; node |
| CL-07 | claim_level_evidence: Kapoor and Narayanan 2023 (reproducibility is not validity) | c (concede) | claim: merged (redteam-RP-157, awaiting re-review); revised_claim; node |

63 findings answered (status: answered, awaiting the lead's re-review). Unanswered: 0.

## Round-3 re-review (review-round3-C20) changes

- Warrant: reviewer's word-neutral text (R1 adds Malka; R2 adds mirdata and Six, "repeated seeds" attributed to
  Henderson; R3 names Sturm and attributes the condition to Pawel; R4 Pineau, Raff, Six).
- Qualifiers: Bouthillier replaced by Chen 2022; stale "RP-157 merges pending re-review" removed (T021 done).
- Response: scoped to one machine, one build; the "LLM-run differences are not realisation artefacts" clause dropped.
- Edges: "justifications: trace.md" added (rows 18-24); P4 basis stated in row 24.
- Flagged for the lead (not edited, outside write scope): argument-map.md lines 32-33 ("P1 + P4 -> reproducibility:
  ... pinned artifacts (C20) make outputs repeatable for a fixed plan and seed") read as a general reproducibility claim
  and conflict with the narrowed C20 (deterministic offline path only, measured on one machine and one build; LLM
  outputs recorded, not reproducible; repetition is not replication).
- Counts after review: R1 4/3, R2 4/4, R3 4/4, R4 6/2 (counted/direct).

## Round-4 re-review (review-round4-C20) changes

- Qualifiers: "Chen 2022" -> "Chen et al. 2022" (distinct from Chen-Zaharia-Zou); Check line replaced. Node: 269 words
  by this file's count (limit 275).
- lit/C20.json counterargument: LLM-run differences "can be separated from realisation, to the extent the plans take the
  deterministic path X1 tested (one machine, one build; fixtures and briefs, not recorded LLM plans)".
- Flagged for the lead (not edited): argument-map.md line 27 ("keep accepted work intact and reproducible"), lines 32-33
  ("pinned artifacts (C20) make outputs repeatable for a fixed plan and seed") lack the deterministic-path and
  one-machine/one-build scope, and line 69 still shows C20's original claim text as pending.

## Round 5 (review-round5-C20, 2026-12-03)

- Required fixes applied: W1 (Kapoor and Narayanan entailment/bearing: model info sheets are the authors' argument,
  not a tested detection; Sec 3.4 caveat), W2 (C20-R4 argument_note revision 7), W4-W6 (gaps: counts after
  review-round5-C20; store.h:265-289 and transcripts.cpp:63-64 at origin/main a3408665; deviations.md item 18).
  Optional applied: W3 (Kapoor locator), W7 (Check line), W8 (MARBLE proceedings_doi, pages, cache_file).
- Node: 269 words by this file's count (bold labels counted, heading and Check line excluded; limit 275). Only the
  Check line changed; the node never named model info sheets.
- Counts unchanged (simulated integrate.py rules): R1 4/3, R2 4/4, R3 4/4, R4 6/2.
- Still flagged for the lead (not edited): argument-map.md lines 27, 32-33 and 69 (C20 scope).

## Checklist-review node fixes (2026-12-03)

Edge relation to C01 is now "depends on C01" (an allowed relation), replacing "takes over C01's repeatability". Edge
statuses checked read-only against the target nodes:

| Edge | Target node says | Status |
|---|---|---|
| depends on C01 | Edges field has no C20 edge (C20 named only in Experiments and the displaced-reasons proposal) | flagged |
| supports C03 | "depends on C20" | reciprocated |
| supported by C09 (auditability only) | "supports C20 auditability, not repeatability" | reciprocated |
| supports C11-R1, qualifies C11 | "C20 supports C11-R1 (fixed interface) and qualifies C11 (proposed; reciprocated)" | reciprocated |
| related to C19 (provenance) | "related to ... C20 (proposed)" | reciprocated (proposed) |
| related to C14 (X7) | "relates to C20 (X7 negative)" | reciprocated |
| P4 with C07, C08, C09 | C07, C08 list C20 in P4; C09 states C20 (auditability); argument-map.md P4 row | reciprocated |

The node states the statuses in its Edges field; justifications stay in rows 18-24. Six fields 273 words (whitespace
tokens of the six bulleted fields with their bold labels; heading and Check line excluded).

## Joining clause (RP-002 FR-002, checklist review 2026-12-03)

| # | Field | Statement | Source |
|---|---|---|---|
| J1 | Warrant | Jointly, R1-R2 make the path re-executable, R3-R4 inspectable | lit/C20.json `revised_claim` ("re-executable and inspectable"); C20-R1 (pinning removes a failure class), R2 (fixed interface), R3 (negatives reported with configuration and runs), R4 (recorded code and trails make audit possible) `revised_text` |
| J2 | Edges | Label "Edges" (was "Edges (proposed)"); every listed edge is reciprocated (RP-002 T054/T055) | Checklist-review node fixes table above |

Six fields 268 -> 275 words (whitespace tokens of the six bulleted fields with their bold labels; heading and Check line
excluded).
