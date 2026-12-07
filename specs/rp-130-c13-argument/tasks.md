# Tasks: Argument node C13 (RP-130)

**Input**: specs/rp-130-c13-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/node-c13.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" and after RP-086..RP-089 are implemented.
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Create `specs/rp-130-c13-argument/trace.md` with the header row `field | statement | source type | source id | locator` and an edge table `other claim | relation | reason | checked against | kept or dropped`

## Phase 2: Foundational
- [X] T002 Re-read lit/C13.json (revised_claim, reasons, argument_notes after RP-086..RP-089) and list the C13 rows of claim-evidence-matrix.csv with counted True (expected 12; direct R1 2, R2 2, R3 1, R4 1); record any change in wording or count from research.md D3 in trace.md
- [X] T003 [P] Re-read counterarguments.md § C13 and experiments.md X1-X7; note which results bear on C13 (X6, X7) and which do not (X1-X5) in trace.md

## Phase 3: User Story 1 - Complete argument node (P1)
Goal: the six-field node in argument-nodes/C13.md, about 250 words or fewer, every statement traced.
Independent test: quickstart.md steps 1-5.
- [X] T004 [US1] Create argument-nodes/C13.md with the block of contracts/node-c13.md: heading "### C13 (RP-130) - Symbolic metrics are diagnostics" and the field "Claim (final)" distilled from lit/C13.json revised_claim per research.md D1 (no new content)
- [X] T005 [US1] Write "Warrant" per research.md D2: C13, because R1 (selected constructs), R2 (matched genre/corpus reference), R3 (exploitable under strong pressure), R4 (uncertainty and missingness); state why the four jointly entail the diagnostic reading; cite only counted links
- [X] T006 [US1] Write "Qualifiers" per research.md D3: directional agreement in narrow styles; R2 encoding effect not established; R3 risk bounded for small pools (NotaGen and Wu et al. named only as "pending re-review" if merged); R4 missingness evidence non-music; MidiGenesis metrics not perceptually validated
- [X] T007 [US1] Write "Strongest counterargument" and "Response" per research.md D4: metric bundles agree directionally with listening tests (Jazz Transformer, Sequence Tutor, partial Yang and Lerch); concession ("diagnostic" is not "unrelated to quality") and rebuttal (directional, narrow styles, matched references, no computed correlations in the Jazz Transformer case)
- [X] T008 [US1] Write "Experiments" per research.md D5: X6 (5 of 5 testable pitch metrics behaved as constructs predict; 2 expectations misassigned; velocity invariance partly failed; 39 of 110 metrics reported through the CLI; construct checks only), X7 (composite kept non-dominated candidates at the random-ranking rate), X1-X5 do not bear on C13; no claim of better music
- [X] T009 [US1] Add "Check: pending (lead), see adversarial-review.md round 2" and fill a trace.md row for every node statement (source: counted matrix row, register entry or X result)

## Phase 4: User Story 2 - Edges justified (P2)
Goal: each edge names a claim, a relation and a one-clause reason checked against the other claim's text.
Independent test: quickstart.md step 4 (edge rows).
- [X] T010 [US2] Check each proposed edge against the other claim's current text (lit/C05.json, lit/C06.json, lit/C14.json, lit/C19.json claim_text and revised_claim; argument-map.md dependency lines): qualifies C05, qualifies C06, supports C14, jointly with C19 (P5 limits); record kept or dropped with reason in trace.md
- [X] T011 [US2] Write the "Edges" field of argument-nodes/C13.md with the kept edges only

## Phase 5: Polish
- [X] T012 Count words of argument-nodes/C13.md (target about 250 or fewer, heading and Check line excluded); tighten wording if over
- [X] T013 Run quickstart.md steps 1-7; confirm no change to argument-map.md, lit/*.json or the manuscript; note that checklists/argument.md stays open for the independent reviewer; status for the lead: "implemented, node ready for adversarial check"

## Dependencies
RP-086..RP-089 implemented → T001 → T002, T003 (parallel) → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 →
T012 → T013. US2 depends on US1's node file.

## Parallel example
T002 and T003 read different sources and can run together.

## Implementation strategy
MVP = US1 (node with five fields traced); then edges (US2); polish closes the feature.

## Phase 6: Convergence
- [X] T014 Cut argument-nodes/C13.md to <= 275 words (target 250): drop the "X1-X5 do not bear on C13" sentence, compress Edges, remove the stale "Revision-3 merges await re-review" line per review-round3-C13 node_review issues 1 and 3 and FR-001 (contradicts)
- [X] T015 Replace the Skalse qualifier with: selection from small pools limits optimisation pressure (Beirami et al., KL at most log n) but large pools ranked by an imperfect score can still be exploited (Huang et al. 2025), both counterargument/qualifier entries, not counted links per review-round3-C13 node_review issue 2 and FR-004 (contradicts)
- [X] T016 Update the warrant with the reviewed round-3 links (Huang et al. 2025 R1, audio; Kumar and Sarmento R2; Wu et al. 2026 R3, the direct symbolic RL case; Yin et al. 2023 R4); do not cite Beirami, Madaan or McFee as support per review-round3-C13 node_review issue 3 and FR-003 (partial)
- [X] T017 Rewrite the strongest counterargument to lead with Huang et al.'s MAD (tau 0.62 with listener preference, p 0.07, 7 audio systems) and NotaGen (proxy optimisation raised listener-preferred musicality), answered: directional, narrow, reference-matched, moderate pressure, NotaGen untested for significance per review-round3-C13 node_review issue 4 and FR-005 (partial)
- [X] T018 Correct the X7 edge: five objectives nearly uncorrelated (median |rho| <= 0.22) and the composite's top 3 kept non-dominated candidates at the random-ranking rate (0.68 vs 0.70), so no evidence the composite discards trade-offs per review-round3-C13 node_review issue 5 and FR-006 (contradicts)
- [X] T019 Update lit/C13.json claim-level fields: revised_claim adds Huang et al. 2025 directional agreement; counterargument replaces '(Skalse et al. Sec 5.2)' with the Beirami/Huang 2025 wording; gaps drops 'two works each' and 'Theis not read'; wording_log entry. Deviation from FR-008 recorded: the ledger acceptance of RP-130 requires answers in lit/C13.json per review-round3-C13 claim_wording (partial)
- [X] T020 Update trace.md to map every new node statement to its source (counted link, counterargument entry, experiment) with the new word count per FR-007 (partial)

## Phase 7: Convergence
- [X] T021 Restore a minimal statement that X1-X5 do not bear on C13 in the Experiments field of argument-nodes/C13.md, keeping the file at <= 275 words per FR-006 (partial)

## Phase 8: Convergence (red team RP-150)
- [X] T022 Replace the node's strongest counterargument with the red team's (distribution metrics ranked systems as listener panels did: Lehmkuhl et al. 2025 symbolic, Grotschla et al. 2025 audio, MuQ-Eval) and answer it by separating system-level ranking (supported) from judging individual pieces or candidates (what MidiGenesis does; no symbolic per-piece validation) per redteam-C13 strongest_counterargument (contradicts)
- [X] T023 Update the node warrant and qualifiers for the red-team outcomes: R1 conceded (per-metric construct capture untested; Lerch and Yang and Lerch indirect), R2 encoding limited to embedding metrics (FMD MIDI vs ABC), R3 narrowed (moderate KL-anchored pressure usually helped; MidiGenesis selection-only pressure about 1.4 nats; X7), R4 with the uncertainty size (about 1-2%) and Radzikowski as direct symbolic case; keep X6, X7, "X1-X5: none" and edges; whole file <= 275 words by wc -w per redteam-C13 claim_verdict and coordinator brief (contradicts)
- [X] T024 Update lit/C13.json claim-level revised_claim to the red team's proposed narrow wording (construct capture checked per metric; matched genre/corpus reference and encoding; exploitable under strong optimisation; system-level agreement does not license judging individual pieces), counterargument, gaps (per-piece symbolic validation; MidiGenesis per-metric construct tests; encoding effect for hand-crafted features) and a wording_log entry per redteam-C13 proposed_claim_wording (partial)
- [X] T025 Append a red-team revision section to trace.md mapping every changed node statement to its source and giving the new word count per FR-007 (partial)

## Phase 9: Convergence (review-round4-C13)
- [X] T026 Rewrite the node: drop the ten-candidate/1.4-nat premise (one ranking of ten moves at most about 1.4 nats, but evolutionary search iterates selection, so exploitation is a live risk); keep Radzikowski out of the warrant until re-reviewed; MuQ-Eval as a learned per-sample evaluator; "none was found"; "several music studies report listener gains"; "gaps of a few percent"; <= 275 words per review-round4-C13 node_review (contradicts)
- [X] T027 Update lit/C13.json revised_claim and counterargument (Lehmkuhl: FMD exact, KLD/OA close; Grotschla: every FAD variant in the listeners' direction over 7,800 preferences; iterated search wording) and gaps; add a claim-level redteam_response with CL-01.. items for verdict, strongest_counterargument and proposed wording; wording_log entry per review-round4-C13 claim_wording and reconcile-brief answer codes (contradicts)
- [X] T028 Append a round-4 section to trace.md and run the links source_url/access/cache_sha256 check per reconcile-brief "Never break counting" (partial)

## Phase 10: Code alignment (paper-code-mismatches item(s) 13, 17, 2026-12-03)

**Goal**: paper text for C13 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T029 Verify the code facts of paper-code-mismatches item(s) 13, 17 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/evolution/campaign.cpp:160-164 (unguarded composite), MG-622 guards in src/mcp/evolution_tools.cpp only, src/cli/main.cpp:204-235 (CLI analyze subset), src/analysis/ranking.cpp unknown policy; MG-622 pending in the engineering ledger
- [X] T030 Correct `docs/lab/paper/evidence/literature/C13.json` to match the code, neutrally and without product promises: C13-R3 `argument_note`, `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T031 Correct `docs/lab/paper/argument-nodes/C13.md`: Qualifiers: MG-622 guards cover MCP evolve tools only; CLI campaign unguarded (six fields <= 275); shorten fields, never drop them
- [X] T032 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C13.json` parses

## Phase 11: Convergence

- [X] T033 Add a row to `trace.md` for the code-alignment C13 node change: Qualifiers clause (MG-622 guards cover MCP evolve tools only; CLI campaign unguarded), sourced to lit/C13.json gaps and C13-R3 argument_note (src/evolution/campaign.cpp:160-164), so every node sentence stays traced per quickstart trace audit (partial)

## Phase 12: Convergence (review-round5-C13)

- [X] T034 Update lit/C13.json revised_claim and counterargument to the narrow-margin and correlation wording for Lehmkuhl and Grotschla with wording_log entries per review-round5-C13 issue 3 (contradicts)
- [X] T035 Change the node's strongest counterargument to 'ranked systems roughly as listener panels did' and keep the six fields <= 275 words (six-field count including bold labels) per review-round5-C13 issue 5 and node_review (partial)
- [X] T036 Correct gaps: MG-622 guards 'gated 2026-12-03'; CLI analyze reports 39 baseline plus 8 song-level metrics (src/cli/main.cpp:219-226 verified at origin/main); RP-150 merges re-reviewed with round-5 counts R1 6/1, R2 7/5, R3 5/2, R4 9/3 per review-round5-C13 issues 6, 7 and closure (contradicts)
- [X] T037 Add a top-level round5_review_response in lit/C13.json answering every review-round5-C13 issue with answer_type a/b/c/d, append a round-5 section to trace.md, run the T10 scan and the links source_url/access check and simulate integrate.py counts per reconcile-brief (missing)

## Phase 13: Convergence (RP-002 FR-002 joining clause, 2026-12-03)

- [X] T038 Add a joining clause to the C13 Warrant in docs/lab/paper/argument-nodes/C13.md saying how R1-R4 together reach the claim: "Jointly: R1 bars a quality reading; R2-R4 make values conditional: diagnostics." (R1 'none shown to stand for overall quality' = 'not universal musical-quality measures'; R2 matched reference, R3 exploitation under strong optimisation, R4 seed uncertainty make values conditional = 'diagnostics'); nothing stronger than Claim (final), no new facts, per specs/rp-002-argument-nodes/spec.md FR-002 and its 'Checklist review 2026-12-03' clarification (missing)
- [X] T039 Keep the six fields <= 275 words by the RP-002 count (node_words.py): trimmed 'has been shown' to 'is shown', the years after Lehmkuhl et al. and Grotschla et al. (unique in the node), ', so' to ':' and ', and no' to '; no'; no qualifier, concession or number dropped; 269 -> 275 (partial)

## Phase 14: Convergence

- [X] T040 Replace the Clarification word rule ("`wc -w` on the node file without its heading line and its `Check:` line, at most 275": the node counts 281 that way) by the RP-002 rule (six field lines, bold labels included; heading, bullet markers and Check excluded: 275; hard limit 275), with a dated note, per SC-001 and spec Clarifications (checklist review 2026-12-03) (contradicts) — done: spec.md Clarification word rule now states the RP-002 rule (275; hard limit 275) with a dated note on the old count (281)
- [X] T041 Update the trace.md Warrant row "Jointly: R1 bars a quality reading; R2-R4 make values conditional: diagnostics" to the node text "Jointly, R1 bars reading quality; R2-R4 make values conditional, hence diagnostic.", per contracts/node-c13.md (every statement traced) (partial) — done: trace.md Warrant row now quotes the node: "Jointly, R1 bars reading quality; R2-R4 make values conditional, hence diagnostic."

## Phase 15: Convergence

- [X] T042 Replace quickstart step 2 (whole-file `\S+` count: prints 300) with the RP-002 six-field one-liner the spec Clarification names since T040 (six field lines, bold labels included; heading, bullet markers and Check line excluded), with a dated note, per SC-001 and spec Clarifications (contradicts) — done: quickstart step 2 runs the RP-002 one-liner (prints '6 275') with a dated note

## Phase 16: Convergence (RP-150 T014 OpenAlex rerun)

- [X] T043 Answer the T014 red-team finding in argument node C13 (Qualifiers name MusicRL with its over-optimisation arm; Check line notes the rerun, no verdict change), add CL-05 to C13.json redteam_response, and confirm the node stays <= 275 words (270) per redteam-C13 openalex_rerun_t014 and SC-001 (missing)
