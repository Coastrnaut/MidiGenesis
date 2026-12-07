# Tasks: Argument node C10 (RP-127)

**Input**: specs/rp-127-c10-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c10-node.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/`. Scratch work goes in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c10/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: starts only after the lead's "proceed" and after RP-074..RP-077 are implemented (FR-008). Writes only
argument-nodes/C10.md and this feature's quickstart Results; no argument-map.md, manuscript or ledger edits; no git
writes (FR-001, FR-009).

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Confirm RP-074..RP-077 tasks are complete (their quickstart Results exist) in specs/rp-074-c10-r1-evidence/quickstart.md .. specs/rp-077-c10-r4-evidence/quickstart.md
- [X] T002 [P] Read the final lit/C10.json: revised claim text, each reason's revised_text, argument_note, links (counted vs merged with "revision": 3, awaiting re-review) and contrary entries; list them in sk-c10/node-inputs.txt
- [X] T003 [P] Read the C10 rows of claim-evidence-matrix.csv (counted links, directness), the C10 entry of counterarguments.md, the X1-X7 Setup and results of experiments.md and the RQ10 arm status in preregistration.json; add them to sk-c10/node-inputs.txt

## Phase 2: Foundational (blocking)

- [X] T004 Build the trace table (statement → source: matrix row, counterarguments.md entry, experiments.md result or merged link marked "provisional") with an empty statement column in sk-c10/c10-trace.md
- [X] T005 Pick the strongest counterargument by the rule "defeats the most reasons if true; ties go to the entry with direct LLM evidence" (default: disclosure is driven mainly by what is sent to the accepted provider, touching R1-R3) and record the choice in sk-c10/c10-trace.md

## Phase 3: User Story 1 - why C10 holds and how far (P1)

Goal: docs/lab/paper/argument-nodes/C10.md holds the six fields, traced, at most 275 words.

Independent test: quickstart.md steps 1-3.

- [X] T006 [US1] Draft **Final wording** from the revised claim in lit/C10.json (design rationale; parties other than the accepted provider; no guarantee) in sk-c10/c10-draft.md
- [X] T007 [US1] Draft **Warrant** as "C10, because R1-R4": request (R1), payload (R2), destination (R3) and retention (R4) together bound what leaves the machine and who keeps it, per research.md, in sk-c10/c10-draft.md
- [X] T008 [US1] Draft **Qualifiers**: no privacy guarantee claimed; after consent the accepted provider receives the plan (FR-012); no measured reduction in an offline-by-default LLM application; loopback-bound, access-controlled local serving only if RP-074 merged the exposed-server contrary evidence; weaker local models (PAPILLON quality concession), in sk-c10/c10-draft.md
- [X] T009 [US1] Draft **Counterargument** with the T005 choice: partly concede (the accepted provider still receives the plan) and partly rebut (R1-R4 still limit other parties, payload size, destinations and retention), each sentence traced, in sk-c10/c10-draft.md
- [X] T010 [US1] Draft **Experiments**: no X experiment measures disclosure (SC-004); the RQ10 network-boundary traffic-capture arm is deferred (FR-013); X1-X7 ran with no network and no provider and 1,096 logged CLI commands exited 0, cited only as feasibility of offline operation, in sk-c10/c10-draft.md
- [X] T011 [US1] Fill the trace table for every sentence of T006-T010; replace or mark "provisional" any sentence whose only support is a merged link awaiting re-review (FR-010); if an evidence feature dropped all its new candidates, rest the sentence on counted links only, in sk-c10/c10-trace.md

## Phase 4: User Story 2 - edges consistent with the thesis (P2)

Goal: Edges name relation, justification and status.

Independent test: SC-005; contract item on edges.

- [X] T012 [US2] Draft **Edges**: qualifies C04-C06 provider use (confirmed); depends on C11 provider-neutral layer (flagged for the lead); related to C12 bounded calls (flagged for the lead); qualifies C09 persistence for opt-in transcripts (flagged for the lead); one-clause justification each; check none is circular and each is consistent with argument-map.md "C10-C12 bound the cost of P3", in sk-c10/c10-draft.md

## Phase 5: Polish

- [X] T013 Write the node with a `## C10` heading, the six bold-labelled fields in parent order and a source note (outside the word count) listing lit/C10.json, claim-evidence-matrix.csv, counterarguments.md, experiments.md and preregistration.json, to argument-nodes/C10.md
- [X] T014 Run quickstart.md step 1 (six True, at most 275 words); trim if over, in argument-nodes/C10.md
- [X] T015 Run quickstart.md steps 2-4 against sk-c10/c10-trace.md; fix any untraced statement (SC-002) in argument-nodes/C10.md
- [X] T016 Append Results (word count, fields present, untraced statements 0, provisional links used, edges confirmed vs flagged, strongest counterargument chosen) under a "Results" heading in specs/rp-127-c10-argument/quickstart.md

## Dependencies

- RP-074..RP-077 → Phase 1 → Phase 2 → US1 → US2 → Polish. US2 needs only Phase 2 and could be drafted alongside US1,
  but T013 needs both.
- Within US1: T006-T010 are sequential edits of one draft; T011 needs T006-T010.

## Parallel example

- T002 and T003 read different files and run together.

## Implementation strategy

MVP: US1 (five traced fields). Then US2 (edges) and the node file. Stop at "implemented, awaiting the lead's
adversarial check"; the lead merges the node into argument-map.md.

## Phase 6: Convergence

- [X] T017 Reconcile the node heading with FR-011: the node uses the sibling-node form `### C10 (RP-127) - ...` with "Claim (final)" and "Strongest counterargument" labels, while FR-011 names a `## C10` heading; the lead chooses one form for all nodes when merging into argument-map.md, in docs/lab/paper/argument-nodes/C10.md per FR-011 (contradicts) — done: spec.md FR-011 and Clarifications now name the sibling-node form `### C10 (RP-127) - <short title>` (checklist pass, 2026-12-03); node heading unchanged. 15 of 20 nodes use this form; C03, C07, C08, C14 and C15 use `## Cxx`

## Phase 7: Convergence

- [X] T018 Replace the warrant's last sentence with "Request, payload and destination bound what leaves the machine; retention bounds what is kept on it." per lit/review-round3-C10.json node_review, in docs/lab/paper/argument-nodes/C10.md per FR-003 (contradicts)
- [X] T019 Correct the PAPILLON attribution (88.2 to 77.2 is the cost of redacting the query sent to the remote model, not local-model weakness), drop the stale "Progent's tool policies are an analogy" qualifier (Silent Egress now gives one small direct test), and promote the loopback-binding (POMACS; Ollama in the Wild) and no-relay/redirect (EchoLeak) qualifiers, in docs/lab/paper/argument-nodes/C10.md per FR-004 (contradicts)
- [X] T020 Replace "depends on C11" with "qualifies C11" (C10 limits when C11's layer may call a remote provider; consistent with C11 depends on C10, no cycle), in docs/lab/paper/argument-nodes/C10.md per FR-014 (contradicts)
- [X] T021 Update Open items to the round-3 statuses (counted now; Rescriber, CHI walkthrough and Wang in R4 stay uncounted), refresh the warrant citations to counted links after the fixes, keep the six fields at 275 words or fewer, and update the trace table and quickstart Results, in docs/lab/paper/argument-nodes/C10.md per SC-002, SC-003 (partial)

## Phase 8: Convergence

- [X] T022 Put the red team's strongest counterargument (declared boundaries are not measured disclosure; RQ10 traffic capture deferred) and the honest answer in the node's counterargument field, in docs/lab/paper/argument-nodes/C10.md per redteam-C10.json strongest_counterargument (contradicts)
- [X] T023 Update revised_claim per redteam-C10.json proposed_claim_wording (fewer content categories; effect on MidiGenesis traffic unmeasured; minimization does not bound inference) with a wording_log entry, and set the node's Claim (final) to match, in lit/C10.json and docs/lab/paper/argument-nodes/C10.md per redteam-C10.json claim_verdict (partial)
- [X] T024 Revise the warrant and qualifiers: PAPILLON as hybrid evidence, R1 limited to the generation path, R2 limited to volume and categories, R3 proviso with Weichselbaum, R4 default-off retention of general chat content; mark merges awaiting re-review "(pending re-review)"; at most 275 words, in docs/lab/paper/argument-nodes/C10.md per redteam-C10.json reasons verdicts (contradicts)
- [X] T025 Update Open items, the trace table and the quickstart Results for the red-team pass, in docs/lab/paper/argument-nodes/C10.md and specs/rp-127-c10-argument/quickstart.md per SC-002, SC-003 (partial)

## Phase 9: Convergence

- [X] T026 Rewrite the node warrant R1: the offline path issues no provider request by construction (rationale: Kleppmann et al.; Spiekermann and Cranor); measured hybrid pipelines leak less when work stays local (PAPILLON; LLM-Redactor, 43.6% vs 94%); PAPILLON no longer cited for "sends nothing", in docs/lab/paper/argument-nodes/C10.md per review-round4-C10.json node_review and RT1-06 (contradicts)
- [X] T027 Correct the strongest-counterargument response in the node and the claim-level counterargument in lit/C10.json: "no traffic capture shows it; in-process counters (MG-292) cover startup, idle, settings edits and declined consent only", not "no observation", in docs/lab/paper/argument-nodes/C10.md and lit/C10.json per review-round4-C10.json node_review and RT1-02 (contradicts)
- [X] T028 Replace sentence 2 of revised_claim per claim_wording.proposed_revised_claim_sentence_2 ("not been captured", in-process tests at startup and idle) with a wording_log entry, and set the node Claim (final) to match, in lit/C10.json and docs/lab/paper/argument-nodes/C10.md per review-round4-C10.json claim_wording (contradicts)
- [X] T029 Update the node qualifiers and open items: remove stale "(pending re-review)" for the reviewed round-3 merges; fold in "removed values stay reconstructable (Ganesh; Xin, 45-74%)" and "most deployed web script allowlists contained a bypassable host (Weichselbaum: 14 of 15 hosts; 75.81%)"; add Brandimarte (control paradox, pending re-review); drop 94.68% from open items, in docs/lab/paper/argument-nodes/C10.md per review-round4-C10.json node_review (partial)
- [X] T030 Fix the C04-C06 edge to match those nodes (read only): C04.md, C05.md, C06.md do not reciprocate; mark it as resting on argument-map.md P5 ("C10-C12 bound the cost of P3"), flagged, not confirmed, in docs/lab/paper/argument-nodes/C10.md per review-round4-C10.json node_review (contradicts)
- [X] T031 Add claim-level redteam_response items CL-01.. (claim_verdict, strongest_counterargument, proposed_claim_wording) with answer_type per the brief legend, in lit/C10.json per review-round4-C10.json redteam_response_review (missing)
- [X] T032 Name Silent Egress as the only destination-allowlist test in warrant R3 (CaMeL and Progent are tool-time policies), apply the 16-word cut ("Request, payload and destination ... kept on it."), keep the six fields at 275 words or fewer, update the quickstart Results, in docs/lab/paper/argument-nodes/C10.md and specs/rp-127-c10-argument/quickstart.md per review-round4-C10.json node_review and SC-002 (partial)

## Phase 10: Code alignment (paper-code-mismatches item(s) 9, 2026-12-03)

**Goal**: paper text for C10 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T033 Verify the code facts of paper-code-mismatches item(s) 9 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/ai/privacy.cpp:250-258 (tool-result content not redacted), include/midigenesis/ai/provider.h:47-51; no loopback-bind check
- [X] T034 Correct `docs/lab/paper/evidence/literature/C10.json` to match the code, neutrally and without product promises: C10-R1 and C10-R2 `argument_note`, `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T035 Correct `docs/lab/paper/argument-nodes/C10.md`: Qualifiers: loopback binding unchecked, tool results unredacted (six fields <= 275); shorten fields, never drop them
- [X] T036 Correct the shared paper text that states the same thing: manuscript.md §3.4 redaction sentence
- [X] T037 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C10.json` parses

## Phase 11: Convergence

- [X] T038 Make the MG-292 scope one list (startup, short idle, settings edits, declined consent) in revised_claim sentence 2 (proposed parenthesis) and the counterargument; wording_log entries, in lit/C10.json per review-round5-C10.json code_fact_checks[2] and wording_proposals (contradicts)
- [X] T039 Replace the gaps code-alignment sentence with the proposed wording naming the song.summary/song.notes track-name path and the client-side loopback enforcement, neutrally with file:line and 'reported to engineering'; wording_log entry, in lit/C10.json per review-round5-C10.json wording_proposals C10.gaps (contradicts)
- [X] T040 Update the node: Response 'startup, short idle, settings edits and declined consent only'; Qualifiers 'tool results unredacted (track names via song.summary)' and 'Brandimarte et al.' without pending; Claim 'No traffic capture'; Edges 'C12 (consent; reciprocated); C09 (flagged)'; Open items without pending Brandimarte; six fields <= 275 words (wc -w including labels), in docs/lab/paper/argument-nodes/C10.md per review-round5-C10.json node_review (contradicts)
- [X] T041 Record a claim-level round-5 review_response (closure, engineering proposal reported, no new red team), update CL-02 if its MG-292 list differs, run quality_gate scan and the counting/source_url check, update the quickstart Results, in lit/C10.json and specs/rp-127-c10-argument/quickstart.md per review-round5-C10.json claims and closure (partial)

## Phase 12: Checklist-review node fixes (2026-12-03)

**Goal**: the node meets its own feature spec after the checklist pass. **Independent test**: the six fields are <= 275 words by the stated count and every changed statement traces to a counted link, register entry or experiments.md.

- [X] T042 Node docs/lab/paper/argument-nodes/C10.md: Experiments state that no experiment measures disclosure and that the preregistered RQ10 traffic capture is deferred; X1-X7 'ran with no network and no provider' (the 1,096-command figure excludes X4); six fields <= 275 words (whitespace tokens of the six bulleted fields with bold labels; heading, open items, Sources and Check excluded) — done: Experiments: "none measures disclosure; the preregistered RQ10 traffic capture is deferred. X1-X7 ran with no network and no provider"; 271 words
- [X] T043 Node C10.md: add a joint-entailment warrant sentence; give the C09 edge an allowed relation (qualifies C09) with a reason and status (flagged: C09 names no C10 edge); restate C04-C06 as reciprocated (each lists 'qualified by C10 (consent)') and C11 as reciprocated; update the open-items note — done: warrant "Jointly: R1 cuts requests; R2-R3 bound what the rest carry and where; R4 removes the default store"; Edges: C04-C06, C11, C12 reciprocated; qualifies C09 (flagged); open items updated
- [X] T044 lit/C10.json: prefix the C10-R4 entailment of arXiv 2610.41045 with the 'content' clause tag (RP-077 FR-013) and the Zhan et al. C10-R3 context with 'Mechanism class:' (RP-076 FR-013 form); wording_log entries carry the previous text; verdict, access, source_url, cache_sha256 and directness unchanged — done: two tags added; two wording_log entries with previous text; protected fields asserted unchanged
- [X] T045 Run `python -I scripts/quality_gate.py scan` (T10 clean) and check lit/C10.json parses — done: quality_gate scan 0 wording hits; lit/C10.json parses

## Phase 13: Joining-clause review (independent reviewer, 2026-12-03)

**Goal**: the Warrant's joining clause follows from the four reasons in lit/C10.json (revised_claim, revised_text, argument_note), adds no fact, is no stronger than Claim (final), says how the reasons together reach the claim (RP-002 FR-002) and reads as a plain sentence. **Independent test**: the clause below is in the node; six fields <= 275 by the RP-002 rule.

- [X] T046 Node Warrant joining clause: "Jointly: R1 cuts requests; R2-R3 bound what the rest carry and where; R4 removes the default store." -> "Jointly, R1 cuts requests, R2 and R3 limit what the rest carry and where, and R4 removes the default store." (plain sentence; "limit" matches C10-R2/R3 revised_text; node 271 -> 274) — done
- [X] T047 Run the RP-002 word count and `python -I scripts/quality_gate.py scan` — done

## Phase 14: Node Check line and edge status (RP-002 T057, T042; 2026-12-03)

- [X] T048 Node Check line (outside the word count): "Check: pending (lead adversarial check)" -> "Check: review-round5-C10 — revise, fixes applied; closed (adversarial-review.md, Round 2 (node checks))", from docs/lab/paper/adversarial-review.md "Round 2 (node checks)" — done

## Phase 15: Convergence

- [X] T049 Amend contracts/c10-node.md item 1 ("with `## C10`") to the `### C10 (RP-127) - <short title>` heading that FR-011 and the Clarifications now name, with a dated note, per FR-011 and contracts/c10-node.md item 1 (contradicts) — done: contracts/c10-node.md item 1 now names the heading `### C10 (RP-127) - <short title>` with a dated note
- [X] T050 Update the C10 node Open items sentence "C09 edge (spec clarification: qualifies C09) flagged: C09 names no C10 edge": C09 Edges now list "qualified by C10 (opt-in transcripts)" and C10 Edges mark the edge reciprocated (outside the six fields), per contracts/c10-node.md item 6 (contradicts) — done: C10 Open items now read "C09 edge ... reciprocated: C09 Edges list 'qualified by C10 (opt-in transcripts)'" (outside the six fields; node stays 274)

## Phase 16: Convergence

- [X] T051 Replace quickstart step 1 (old labels `**Final wording`/`**Counterargument`, whole-file count: prints two False and 532) with the RP-002 six-field one-liner (six field lines, bold labels included; heading, bullet markers, Check line and notes excluded), with a dated note, per SC-001/SC-003 (contradicts) — done: quickstart step 1 now runs the RP-002 one-liner (prints '6 274') with a dated note
