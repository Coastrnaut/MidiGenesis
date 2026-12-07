# Tasks: Argument node C15 (RP-132)

**Input**: specs/rp-132-c15-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c15-node.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" and after RP-094..RP-097 are implemented.
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Confirm RP-094..RP-097 report "implemented, awaiting re-review" and re-read lit/C15.json (revised_claim, reason texts, argument notes) as the node's input snapshot

## Phase 2: Foundational
- [X] T002 [P] Extract the counted C15 links from claim-evidence-matrix.csv (rows with claim C15 and counted True) into the trace basis in specs/rp-132-c15-argument/trace.md
- [X] T003 [P] Read the C15 entry of counterarguments.md, the X1-X7 results in experiments.md (X6 table rows for harmony.chord_tone_ratio, melody.motif_recurrence, melody.phrase_development; X7 objective correlations) and the edge lines of argument-nodes/C01.md and argument-nodes/C03.md
- [X] T004 [P] Read the current claim text of lit/C13.json, lit/C14.json and lit/C17.json to decide the C13, C14 and C17 edges

## Phase 3: User Story 1 - A reader sees why C15 holds and how far (P1)
Goal: argument-nodes/C15.md with final wording, warrant, qualifiers and experiments, all traced.
Independent test: quickstart.md steps 1-4 and 6.
- [X] T005 [US1] Write "Final wording" in argument-nodes/C15.md: no more than the revised claim (controllable and checkable measures; checkable separation and crossing; no "better music", no "fewer collisions")
- [X] T006 [US1] Write "Warrant" in argument-nodes/C15.md in "C15, because R1..R4" form: R1-R3 carry the melody-measure clause (Yeh, Choi, Dai; Theme Transformer, MeloForm, SIARCT-CFP; Dai, Jazz Transformer, MeloForm), R4 the register clause (DeepBach, Fischer, McAdams); counted links only
- [X] T007 [US1] Write "Qualifiers" in argument-nodes/C15.md: human-referenced target ranges, not maxima; Western symbolic corpora; R4 perception orchestral, one lab (until re-review); no evidence that range bounds reduce collisions; cited listening results concern their own systems
- [X] T008 [US1] Write "Experiments" in argument-nodes/C15.md: X6 for measurability (chord-tone ratio 24/24, motif recurrence 24/24, phrase development 19/24 lower under pitch shuffle; invariant to tempo, velocity, transposition; construct checks only); X7 touching (chord-tone ratio one of five objectives, near-zero pairwise correlation); X1-X5 not bearing (X1 C01/C03/C20, X2 C01/C17, X3 C03/C16, X4 C07, X5 C08); no experiment varies an explicit chord or motif plan

## Phase 4: User Story 2 - The counterargument is answered or conceded (P1)
Independent test: the node names circularity, concedes control-not-merit and rebuts only in scope.
- [X] T009 [US2] Write "Counterargument" in argument-nodes/C15.md: the counterarguments.md C15 entry (circularity; good melodies depart from chords and literal repetition); concession (gains show control, not merit; Yeh conservative fit, MuseGAN overshoot, Theme Transformer recurrence without development); rebuttal by scope (the claim is controllability and checkability with target ranges)

## Phase 5: User Story 3 - Edges are explicit and non-circular (P2)
Independent test: each edge has relation and one-line justification; P1 → P2 confirmed or revised.
- [X] T010 [US3] Write "Edges" in argument-nodes/C15.md: depends on C01 and C03 (consistent with their nodes' "supports C15"; P1 → P2 confirmed or revised), qualified by C13; C17 and C14 confirmed or dropped against T004 with a reason; relations limited to supports / depends on / qualifies; no circular support
- [X] T011 [US3] Add "Open items" (outside the six fields): links merged in RP-094..RP-097 pending re-review; C15-R3 revised_text "tend to lack" wording; and "Check: pending (lead adversarial check)" in argument-nodes/C15.md

## Phase 6: Polish
- [X] T012 Fill specs/rp-132-c15-argument/trace.md with one row per factual statement in the node (statement, source_type matrix|counterargument|experiment, source_ref); 0 untraced rows
- [X] T013 Count words of the six field bodies (labels, Open items and Check excluded): <= 250, hard limit 275; trim if needed
- [X] T014 Run quickstart.md steps 1-7; confirm argument-map.md, .specify/feature.json and git state are untouched; status for the lead: "node written, awaiting adversarial check"

## Dependencies
T001 → T002..T004 (parallel) → T005..T008 → T009 → T010 → T011 → T012 → T013 → T014.
US2 and US3 depend on US1's wording; the whole feature depends on RP-094..RP-097.

## Parallel opportunities
- T002, T003, T004 read different files and can run together.

## Implementation strategy
MVP = US1 (wording, warrant, qualifiers, experiments). Then US2 counterargument, US3 edges, then trace and word
count. Writes limited to argument-nodes/C15.md and specs/rp-132-c15-argument/trace.md; no git writes.

## Phase 7: Convergence
- [X] T015 Update the Warrant in argument-nodes/C15.md: R1 Yeh, Choi, Dai, MPB, NCT (chord-relative measures computed on generated and real symbolic melodies); R3 Dai, MeloForm, Jazz Transformer, Richards; R2 and R4 unchanged per FR-004/FR-012 and review-round3-C15 node_review (partial)
- [X] T016 Update the Counterargument: concede that chord-tone ratio is a proxy for analysed chord-relative status (NCT about 11% non-chord tones, MPB about one fifth inflections and MAI 0.58-0.74, Reed's stratified rock melodies) and that meeting a repetition target is not merit (MeloForm POP909_lm: 100% control, poorer listening); keep "(pending red team RP-152)" per FR-006 (partial)
- [X] T017 Update Qualifiers: add Brazilian popular (MPB) and film themes; R3 scope "the generator measured among counted links" instead of "one generator family"; R4 one-lab perception (Bogaard partial, register only) per FR-001 (partial)
- [X] T018 Update Edges: C01 and C13 edges marked "proposed" (C01.md now lists "supports C15 ... (proposed)"; C13.md does not reciprocate); C03 and C17 confirmed; C02 "to confirm" per FR-007 (contradicts)
- [X] T019 Move Open items and Check out of the node into specs/rp-132-c15-argument/trace.md (status: red team RP-152 pending), keep the whole node file <= 275 words, and update trace.md rows for the new statements per FR-002/FR-004 (partial)

## Phase 8: Convergence
- [X] T020 Restore in the Experiments field of argument-nodes/C15.md that X7 touches but does not bear on improvement and that X1-X5 (determinism, adherence, parameters, edits, roundtrip) do not bear, keeping the whole file <= 275 words per FR-011 (partial)

## Phase 9: Convergence
- [X] T021 Adopt the red team's proposed claim wording adapted as C15 revised_claim, update the claim counterargument and add a claim-level redteam_response (strongest_counterargument, claim_verdict) in lit/C15.json with a wording_log entry per RP-132 acceptance and RP-152 (missing)
- [X] T022 Rewrite argument-nodes/C15.md: final wording (guards, not quality scores), warrant per narrowed R1-R4, qualifiers (single-timbre, short-span parity, self-calibrated bands), counterargument = RP-152 strongest counterargument with the honest answer, experiments, edges; <= 275 words per FR-001/FR-006 (partial)
- [X] T023 Update specs/rp-132-c15-argument/trace.md with rows for new node statements and the open items (merges awaiting re-review, DeepBach directness, bands to be set) per FR-004 (partial)

## Phase 10: Convergence
- [X] T024 Apply review-round4-C15 claim_wording to C15 revised_claim in lit/C15.json: drop "and attention"; DeepChoir clause "pushing the harmonicity control past a moderate setting slightly lowered listener ratings in one study (DeepChoir; no test reported)"; restate the claim counterargument (slight, untested, one study; a survey asserts (Ji); Yin 30 s, string quartet); add claim-level redteam_response item and a wording_log entry per RP-132 acceptance (contradicts)
- [X] T025 Rewrite argument-nodes/C15.md per review-round4 node_review: Qualifiers "timbre also matters" (no attention); Counterargument qualifies DeepChoir (slight drop, untested, one study), Ji "a survey asserts", Yin "30 s, string quartet", replaces "Merges pending re-review" with the outcome (DeepChoir, Wang, Yin verified; Chen and Popescu partial, not counted); Experiments notes X6 checks exact recurrence only; whole node <= 275 words per FR-001/FR-006 (contradicts)
- [X] T026 Update specs/rp-132-c15-argument/trace.md rows 32-38 (pending -> verified round 4, with corrected wording) and the open items (re-review done; remaining: bands, plan-referenced verification, unread leads; Huron 1989 sought, no OA) per FR-004 (partial)

## Phase 11: Convergence
- [X] T027 Replace the band comparison in the claim-level redteam_response.strongest_counterargument.response with review-round5-C15 proposed_r1_band_response, give that response answer_type "c", add claim_level CL-02 and a wording_log entry, per review-round5 redteam_response_review (contradicts)
- [X] T028 Edit argument-nodes/C15.md: drop the bookkeeping sentence "Re-review: ..." (kept in trace.md); replace "so they confirm plan execution only" with "so checks show consistency with the engine's own output, not human practice"; if words allow, qualify the detection-error qualifier for MG-630 exact-form search; whole file <= 275 words, per review-round5 node_review (contradicts)
- [X] T029 Add round-5 rows to specs/rp-132-c15-argument/trace.md (band response, node wording, re-review outcome moved from the node) per FR-004 (partial)

## Phase 12: Code alignment (paper-code-mismatches item(s) 17, 2026-12-03)

**Goal**: paper text for C15 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T030 Verify the code facts of paper-code-mismatches item(s) 17 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: .autonomy/ledger.json on origin/main: MG-630 pending (4 of 32 Round 5 features pass)
- [X] T031 Correct `docs/lab/paper/evidence/literature/C15.json` to match the code, neutrally and without product promises: C15-R2 `argument_note` (MG-630 marked merged, not yet gated); add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T032 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C15.json` parses

## Phase 13: Round-6 review (review-round6-C15)

**Goal**: every round-6 finding on the claim and node is answered. **Independent test**: claim-level redteam_response has CL-03 with an answer_type; argument-nodes/C15.md is at most 275 words by wc -w on the whole file.

- [X] T033 Decide review-round6-C15 fix 5 (optional Qualifiers rewrite "(MidiGenesis matches exact forms only)" offset by dropping "; X1-X5 do not bear"): check it against FR-011 (Experiments names X1-X5 as not bearing) and the 275-word limit; record the decision as claim-level CL-03 with answer_type (partial)
- [X] T034 Confirm `lit/C15.json` and `argument-nodes/C15.md` carry no "not yet gated" for MG-622, MG-629, MG-630 or MG-637 (all pass on origin/main ef73eb90); report the paper-wide stale phrases (fix 4) to the lead without editing files outside C15 scope (stale)
- [X] T035 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits), check `lit/C15.json` parses and the node word count (missing)

## Phase 14: Joining clause in the Warrant (RP-002 FR-002, 2026-12-03)

**Goal**: the Warrant says how the four reasons together reach the claim (RP-002 FR-002, "Checklist review 2026-12-03" clarification), with no new fact and no claim stronger than Claim (final). **Independent test**: the Warrant ends with one joining clause naming R1-R4; the six fields are <= 275 words by the RP-002 counting rule (whitespace tokens of the six bulleted fields with bold labels; heading, Open items and Check excluded).

- [X] T036 Node Warrant: add "Jointly: R1-R3, controllable, checkable melody structure; R4, part separation." from C15-R1..R4 revised_text and the two-part revised_claim; trims: R3 "repetition is measurable, its realisation generator-dependent", Qualifiers "timbre also matters" dropped (Claim keeps "one segregation cue among several"); X1-X5 mapping kept (FR-011); six fields 272 -> 275 words; trace.md rows 59-61 — done
- [X] T037 Run `python -I scripts/quality_gate.py scan` (T10 clean) and the RP-002 word count — done

## Phase 15: Joining-clause review (independent reviewer, 2026-12-03)

**Goal**: the Warrant's joining clause follows from the four reasons in lit/C15.json (revised_claim, revised_text, argument_note), adds no fact, is no stronger than Claim (final), says how the reasons together reach the claim (RP-002 FR-002) and reads as a plain sentence. **Independent test**: the clause below is in the node; six fields <= 275 by the RP-002 rule.

- [X] T038 Node Warrant joining clause: "Jointly: R1-R3, controllable, checkable melody structure; R4, part separation." -> "Jointly, R1-R3 make melody structure, R4 part separation, checkable." (plain sentence; R3 supports measurability, not control, so the joint statement keeps checkability; control stays in R1, R2; 9 words; node 275) — done
- [X] T039 Run the RP-002 word count and `python -I scripts/quality_gate.py scan` — done
- [X] T040 Trace the new joining clause: trace.md row 62 — done

## Phase 16: Convergence

- [X] T041 Amend contracts/c15-node.md item 4 ("the C15 entry of `counterarguments.md` (circularity)") with a dated note pointing to the closing-checklist Clarification: the node counterargument is the RP-152 red-team objection "not monotone in merit", per FR-006 and contracts/c15-node.md item 4 (partial) — done: contracts/c15-node.md item 4 carries a dated note pointing to the closing-checklist Clarification: the counterargument is the RP-152 red-team objection 'not monotone in merit'

## Phase 17: Convergence

- [X] T042 Update the data-model Check row ("pending (lead adversarial check)") to the recorded state in adversarial-review.md (review-round6-C15, revise, applied), with a dated note, per contracts/c15-node.md item 7 (contradicts) — done: data-model Check row gives the recorded form with a dated note
- [x] T043 Add the Check line to the C15 node (it has none) in the recorded form "- **Check:** review-round6-C15 — revise, applied; closed (adversarial-review.md, Round 2 (node checks))", outside the word count, per contracts/c15-node.md item 7 and rp-002 FR-007 (missing) — open: C15 node edits are outside this pass's scope (lead) — done: Check line added to C15 (2026-12-03), word count unchanged (275)

## Phase 18: Convergence

- [X] T044 Replace quickstart steps 1-2 (labels 'Final wording' and 'Counterargument', which the node no longer uses; prose count) with the RP-002 six-field one-liner (six field lines, bold labels included; heading, bullet markers, Open items and Check excluded), with a dated note, per SC-001/SC-002 (contradicts) — done: quickstart step 1 runs the RP-002 one-liner (prints '6 275'); step 2 marked merged
- [X] T045 Update the data-model Check note "the node line is open, tasks.md T043" now that the node carries the Check line, per contracts/c15-node.md item 7 (partial) — done: data-model note reads "the node line was added 2026-12-03, tasks.md T043"
