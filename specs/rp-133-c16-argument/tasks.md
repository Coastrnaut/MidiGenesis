# Tasks: Argument node C16 (RP-133)

**Input**: specs/rp-133-c16-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c16-node.md, quickstart.md)
**Prerequisites**: RP-098..RP-101 implemented ("implemented, awaiting re-review") and the lead's "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Every shell command sets `SPECIFY_FEATURE_DIRECTORY=specs/rp-133-c16-argument SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup
- [X] T001 Confirm RP-098..RP-101 status and collect per-reason "counted N + merged pending M" from their reports

## Phase 2: Foundational
- [X] T002 [P] Read the C16 rows of claim-evidence-matrix.csv (counted=True only) and the revised claim and argument notes in lit/C16.json
- [X] T003 [P] Read the C16 entry of counterarguments.md, X1 and X3 (and X2, X4-X7 headings) in experiments.md, and the C01, C03, C13, C15, C18, C19 revised claims in lit/C##.json plus argument-nodes/C01.md edges

## Phase 3: User Story 1 - A reader sees why C16 holds and how far (P1)
Goal: node with final wording, warrant, qualifiers and experiments.
Independent test: quickstart.md steps 2-6.
- [X] T004 [US1] Write argument-nodes/C16.md heading and **Claim (final)** per research.md R1 (no stronger than the revised claim; no quality claim)
- [X] T005 [US1] Write **Warrant** ("C16, because ..." R1-R4) and **Qualifiers** (learned models; R2 alignment audio-only; style-relative ranges; cited listening results concern their systems) in argument-nodes/C16.md
- [X] T006 [US1] Write **Experiments**: X3 density (ρ 0.88-0.89 sampled; post hoc 0.97-0.98, truncation deviation noted) and energy limit (ρ ≥ 0.8 in 0 of 6 for velocity); X1 for the counterargument only; X2 (C01/C02), X4 (C07), X5 (C08), X6 (C13), X7 (C14) not bearing

## Phase 4: User Story 2 - Counterargument answered or conceded (P1)
Independent test: quickstart.md step 4 (trace) and contract item 5.
- [X] T007 [US2] Write **Strongest counterargument** (register entry) and **Response**: concede adherence ≠ quality and partly-by-construction adherence (X1); rebut measurability with counted learned-generator evidence (FIGARO ablation, Pop Music Transformer beat STD); answer over-regularisation via R4 ranges; if re-review has counted Senn/Datseris by then, fold the listening concession in

## Phase 5: User Story 3 - Edges explicit and non-circular (P2)
Independent test: quickstart.md step 7.
- [X] T008 [US3] Write **Edges** per research.md R5 (depends on C01; supports C03 if its text relies on followed parameters; qualified by C13; C15/C18 siblings; C19 none), each with relation, justification and status (confirmed/revised/dropped/new)

## Phase 6: Polish
- [X] T009 Add **Open items** (pending merged items per reason; proposed C16-R2 rewording if RP-099 recorded one) and `**Check:** pending (lead adversarial check).` to argument-nodes/C16.md
- [X] T010 Count words of the six field bodies (<= 250, hard 275) and trim if needed
- [X] T011 Fill the trace table in specs/rp-133-c16-argument/research.md (every factual statement → matrix row, register entry or X result); 0 untraced
- [X] T012 Run quickstart.md steps 1-8; confirm argument-map.md untouched; status "node delivered, awaiting lead adversarial check"

## Dependencies
T001 → T002/T003 (parallel) → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012. MVP: US1 + US2.

## Phase 7: Convergence
- [X] T013 Give the C15/C18 sibling edges and the C19 no-edge a one-line justification in docs/lab/paper/argument-nodes/C16.md, keeping the six field bodies <= 250 words (hard 275) per FR-007 (partial)

## Phase 8: Convergence
- [X] T014 Align **Claim (final)** with the adopted revised_claim: timing and density controllable; timing, density and dynamics measurable (dynamics control only jointly, FIGARO Table 3c); symbolic cross-part evidence is one listener rating of fit; style- and tempo-relative soft ranges, per review-round3-C16 node_review issue 1 and lead decision 3 (contradicts)
- [X] T015 Make the counterargument response concede exactly: performed or random microtiming did not raise rated groove or swing over quantized timing and exaggeration lowered it (Senn; Datseris); one systematic jazz pattern did (Nelias, same group as Datseris); cite BEAT only as fidelity that partly answers over-regularisation for its metric, per node_review issues 3-4 (partial)
- [X] T016 Replace "monotone" in **Experiments** with "rank-ordered over 3 distinct sampled levels" (truncation: 0.4 and 0.6 identical), per node_review x_numbers (partial)
- [X] T017 Update **Qualifiers** and **Open items**: symbolic cross-part evidence is one listener rating, onset alignment only in audio; R4 adds Hindustani and Malian corpora (indirect); counted 19 after relabels and R4 rewording (R1 4, R2 3, R3 4, R4 6 incl. Nelias, 0 pending), Datseris and Senn accurate contrary; drop stale pending items, per node_review issues 2 and 6 and lead decisions 1-2 (partial)
- [X] T018 Make **Edges** consistent with C01.md, C03.md, C13.md, C15.md and C18.md as they stand: C01 edge proposed (C01 still reads proposed); depends on C03 (engines realise the parameters), not "supports C03"; C13 qualifier proposed (unreciprocated); C15/C18 sibling proposed, per node_review issue 5 (contradicts)
- [X] T019 Keep the six field bodies <= 275 words and refresh the trace table in specs/rp-133-c16-argument/research.md for every changed statement, per FR-002/FR-004 and lead instruction (partial)

## Phase 9: Convergence
- [X] T020 Narrow lit/C16.json revised_claim to "set and measured" per the red team's proposed claim wording (by construction for a deterministic engine; metre information and conditioning change timing regularity and cross-part relations in learned models, not reliably toward human values; no support for symbolic onset alignment or rule-based role rhythms; velocity a renderer-dependent proxy; soft ranges reported as fidelity) with a wording_log entry, and align **Claim (final)**, per redteam-C16 claim_verdict narrow (contradicts)
- [X] T021 State the red team's strongest counterargument in the node and answer it: conceded by construction; X3 shows the engine does not guarantee adherence (energy did not move velocity, density levels truncated), so measurement is informative, per redteam-C16 strongest_counterargument (partial)
- [X] T022 Rewrite the **Warrant** so R2 gives measurable cross-part relations only and state that MidiGenesis role rhythms have no literature support, per redteam-C16 R2 cherry_picking/overstated_links (contradicts)
- [X] T023 Add to **Qualifiers** that velocity is measured as MIDI numbers with no renderer (Cancino-Chacon Sec 4.1.3) and that preset ranges are hand-set conventions whose closeness is conformity, per redteam-C16 R3/R4 must_answer (missing)
- [X] T024 Update **Open items**: counted 17 (R1 4/4, R2 3/3, R3 4/3, R4 6/2), 11 red-team contrary entries pending re-review, red team answered, per reconcile brief (partial)
- [X] T025 Keep the six fields <= 275 words and add the red-team rows to the trace table in specs/rp-133-c16-argument/research.md, per FR-002/FR-004 (missing)

## Phase 10: Convergence
- [X] T026 Rewrite the node Response: Bar/Position added downbeat salience but no beat-STD gain over a time-shift baseline (no grid effect either); measurement is informative because X3 density levels 0.4 and 0.6 truncated to identical output and drum-strategy energy did not control mean velocity (rho >= 0.8 in 0 of 6); Fradet as invalid backward positions, per review-round4-C16 node_review issues 2-4 and experiment_check (contradicts)
- [X] T027 Correct Open items counts: R1 4 (4), R2 3 (2; JukeDrummer indirect), R3 4 (2; Cancino-Chacon and Oore indirect), R4 6 links in 5 lines (2); total 17 counted, 10 direct; note that directness takes effect through the review files, per review-round4-C16 node_review issue 1 and lead decision 2026-12-03 (contradicts)
- [X] T028 Replace the stale C16.json counterargument with the red team's strongest counterargument as answered, update gaps (Makris 2022 counted; Witek 2014 an R4 contrary entry), and fix the claim-level redteam_response (X3 wording, CL-01.. ids, answer_type), per review-round4-C16 claim_wording (3) and redteam_coverage (contradicts)
- [X] T029 Change 'no study measures' to 'no study found measures' in revised_claim and add that MidiGenesis sets velocity through MGL notes and PATCH VELOCITY and section-energy scaling, not a strategy parameter, with a wording_log entry; mirror in node Claim/Qualifiers, per review-round4-C16 claim_wording (1)(2) and node_review issues 5-6 (partial)
- [X] T030 Keep the Warrant from presenting R2 as support for MidiGenesis role rhythms (R2 replaced: discriminating cross-part metrics), per review-round4-C16 node_review issue 7 (partial)
- [X] T031 Keep the six field bodies <= 275 words and add the round-4 rows to the trace table in specs/rp-133-c16-argument/research.md, per FR-002/FR-004 (partial)

## Phase 11: Convergence
- [X] T032 Replace revised_claim sentence 2 with the reviewer's wording (metre information changes timing statistics; relations between parts are measurable and move with the generation setup; chord agreement across representations under identical chord conditioning) and log it in wording_log, per review-round5-C16 claim_wording and wording_proposals.revised_claim_sentence_2 (contradicts)
- [X] T033 Replace node Claim sentence 2 with the reviewer's node_claim, keeping the six field bodies word-neutral and <= 275, per review-round5-C16 node_review issue 1 and wording_proposals.node_claim (contradicts)
- [X] T034 Update Open items: merged contrary entries reviewed in round 5 (drop 'pending re-review'), BandCondiNet R2 link awaiting re-review and not counted, counts unchanged at 17/10, narrow R2 red team pending, per review-round5-C16 node_review issue 6 (partial)
- [X] T035 Add to C16.json gaps that BandCondiNet (screened full text) ablates cross-track context symbolically on chord agreement, not onset alignment, awaiting review, per review-round5-C16 missed_contrary and redteam_recommendation (partial)
- [X] T036 Add round-5 rows and word count to the trace table in specs/rp-133-c16-argument/research.md, per FR-002/FR-004 (missing)

## Phase 12: Convergence
- [X] T037 Rewrite revised_claim sentence 2 so cross-part metrics are computable and responsive (checked against shuffled-pairing and real-music references), not a warrant by movement; label the counted measures part-to-condition (including the cross-track ablation), part-to-reference or ratings; extend the 'holds by construction' concession to cross-part alignment (rule conformance); wording_log entry, per redteam-C16-R2 claim_level_comment, proposed_claim_wording and review-round6 revised_claim_parenthesis (contradicts)
- [X] T038 Replace 'soft reference ranges' in revised_claim with the component-specific behaviour (soft in song generation and the AI layer; a hard met/missed check at 0.01 BPM with a clamping proposal in the genre specialist, main 7d54b2d0), per lead paper-vs-code audit (contradicts)
- [X] T039 Rewrite node Claim and Warrant (timing statistics (R1); R2 responsive cross-part metrics with references, not role rhythms; construction concession; tempo check), keeping the six field bodies <= 275 words, per review-round6 node_review issues 2 and 4, redteam-C16-R2 claim level and lead audit (contradicts)
- [X] T040 Update Open items: Counted 18, 11 direct; R2 4 (3; JukeDrummer audio, indirect); BandCondiNet reviewed in round 6 and counted; supplementary red team answered with 5 contrary entries merged awaiting re-review, per review-round6 node_review issue 3 (partial)
- [X] T041 Add claim-level redteam_response items CL-04..CL-07 (claim_verdict, claim_level_comment, strongest_counterargument, proposed_claim_wording) with round redteam-RP-153-R2 and answer_type, per redteam-C16-R2 (missing)
- [X] T042 Update C16.json gaps (BandCondiNet counted; both chord links are part-to-condition; no counted link is part-to-part) and counterargument (supplementary red team's strongest counterargument with the answer), per review-round6 claim_wording (3) and redteam-C16-R2 strongest_counterargument (partial)
- [X] T043 Add round-6 rows and the word count to the trace table in specs/rp-133-c16-argument/research.md, per FR-002/FR-004 (missing)

## Phase 13: Convergence
- [X] T044 Apply the reviewer's revised_claim_head, revised_claim_salem and revised_claim_tempo proposals, add 'with overlapping intervals' to the Makris above-real rating, and log it in wording_log, per review-round7-C16 fixes_needed 3 and 5 (contradicts)
- [X] T045 Replace the gaps anchor sentence with the reviewer's gaps_anchor_sentence (MuseGAN and Salem are symbolic works with shuffled or ground-truth anchors), per review-round7-C16 fixes_needed 2 (contradicts)
- [X] T046 Write 'FAD (CLAP)' in the C16.json counterargument, per review-round7-C16 fixes_needed 6 (partial)
- [X] T047 Add the tempo exception path to the node Claim and set Open items to '5 contrary entries merged and reviewed in round 7' (with the 11 earlier merges reviewed), keeping the six field bodies <= 275 words, per review-round7-C16 fixes_needed 8 and 9 (partial)
- [X] T048 Add round-7 rows and the word count to the trace table in specs/rp-133-c16-argument/research.md, per FR-002/FR-004 (missing)

## Phase 14: Convergence (RP-002 FR-002 joining clause, 2026-12-03)

- [X] T049 Add a joining clause to the C16 Warrant in docs/lab/paper/argument-nodes/C16.md saying how R1-R4 together reach the claim: "Jointly, R3 gives measurement, R1-R2 responsiveness, R4 relative targets; none gives quality." (R3 measurable parameters = 'settable and measurable'; R1 timing statistics and R2 responsive cross-part metrics = learned-generator sentences; R4 = 'style- and tempo-relative ranges'; 'No quality claim'); nothing stronger than Claim (final), no new facts, per specs/rp-002-argument-nodes/spec.md FR-002 and its 'Checklist review 2026-12-03' clarification (missing)
- [X] T050 Keep the six fields <= 275 words by the RP-002 count (node_words.py): Warrant compressed ('C16, because' form added; '(R2; not role rhythms)' dropped as it repeats the Qualifiers' role-rhythm sentence; 'are computable and responsive' to 'respond', matching the Claim's 'respond to setup'); Response 'conceded and narrowed' to 'conceded; narrowed', 'Measurement still informs' to 'Measurement informs', and 'drum-strategy energy did not control mean velocity' dropped as it repeats Experiments 'X3 (limit): energy weak, no velocity control (rho >= 0.8 in 0 of 6)'; X3 0.4/0.6 numbers kept; 282 -> 275 (partial)

## Phase 15: Node Check line and edge status (RP-002 T057, T042; 2026-12-03)

- [X] T051 Node Check line (outside the word count): "**Check:** pending (lead adversarial check)." -> "**Check:** review-round8-C16 — revise, fix applied; closed (adversarial-review.md, Round 2 (node checks)).", from docs/lab/paper/adversarial-review.md "Round 2 (node checks)" — done

## Phase 16: Convergence

- [X] T052 Reconcile the C16 Edges with FR-007 and the edge Clarification (labels supports / depends on / qualifies, one-line justification each): "relates to C17" and "C18 sibling" carry no label from that set and no justification in the node or research.md; and refresh research.md trace rows 79-81, which still call the C01, C13 and C18 edges proposed or unreciprocated although C01 now "supports ... C16 (timing parameters)", C13 "qualifies C02-C06, C08, C15-C17" and C18 lists "C16 sibling"; keep six fields <= 275, per FR-007 and contracts/c16-node.md item 7 (partial) — done: C16 Edges now "relates to C17 (energy), C18 (tempo)" (non-inferential label, justification each; Open items note); research.md trace rows refreshed (C01, C13 reciprocated; C17/C18 relates-to rows; C18 still says 'C16 sibling', flagged for RP-135 and argument-map.md); spec Clarification and plan Summary carry dated notes; node 275
- [X] T053 Name the claim each non-bearing experiment tests in the C16 Experiments field ("X2, X4-X7 do not bear" lacks the claims; for example X2 C01, X4 C07, X5 C08, X6 C13, X7 C14), word-neutral, or amend FR-007/SC wording with a dated note if the 275-word limit does not allow it, per spec line 132 and contracts/c16-node.md item 6 (partial) — done: C16 Experiments now "X2, X4-X7 test C01, C07, C08, C13, C14" (per experiments.md RQ labels); word-neutral via three wording cuts (response 'X3 density 0.4 and 0.6 truncated identically', qualifier 'part-to-part onset alignment', counterargument 'rated no better than'); trace rows added; node 275

## Phase 17: Convergence

- [X] T054 Update the data-model Check entry ("pending (lead adversarial check)") to the recorded state the node carries (review-round8-C16), with a dated note, per contracts/c16-node.md (contradicts) — done: data-model Check entry gives the recorded form with a dated note

## Phase 18: Convergence

- [X] T055 Update the C16 Open items note "C18 still lists 'C16 sibling' and argument-map.md 'C16 - C18 siblings': flagged" now that C18 reads "relates to ... C16 (tempo)" and the map row uses the relates-to form (RP-135 T052), outside the six fields, per FR-007/FR-011 and SC-004 (partial) — done: C16 Open items now record both relabels (RP-135 T052, 2026-12-03); six fields unchanged (275)
