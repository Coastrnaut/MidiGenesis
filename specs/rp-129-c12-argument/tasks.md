# Tasks: Argument node C12 (RP-129)

**Input**: Design documents from `specs/rp-129-c12-argument/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-082..RP-085 are implemented (converge done).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-129-c12-argument`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`.

## Phase 1: Setup

- [X] T001 Read the final C12 reasons (`revised_text`, `argument_note`, links with counted/merged status) from `docs/lab/paper/evidence/literature/C12.json` and the C12 rows of `docs/lab/paper/claim-evidence-matrix.csv`; note any wording change since planning in `specs/rp-129-c12-argument/trace.md`
- [X] T002 Read `docs/lab/paper/counterarguments.md` §C12, `docs/lab/paper/experiments.md` §1, §2, §3 (X4) and §4, and `docs/lab/paper/argument-map.md` (read only)

## Phase 2: Foundational

- [X] T003 Create `specs/rp-129-c12-argument/trace.md` with the trace table header (`sentence # | source type | key or section | counted/merged`)

## Phase 3: User Story 1 - Complete C12 node (P1)

**Goal**: six-field node, <= ~250 words, fully traced, no measured-predictability or music-quality claim.
**Independent test**: quickstart steps 1-5.

- [X] T004 [US1] Write `docs/lab/paper/argument-nodes/C12.md` using the block of `specs/rp-129-c12-argument/contracts/node.md`: Claim (final) per research D1; Warrant per D2 (merged items marked "(pending re-review)", each such sentence also citing a counted link)
- [X] T005 [US1] Add Qualifiers (home-field evidence, LLM studies partly preprints, no music-tool measurement, no-resend trades availability) and Strongest counterargument with concession and rebuttal per research D3 to `docs/lab/paper/argument-nodes/C12.md`
- [X] T006 [US1] Add Experiments per research D4 (X1-X7: no network, no spend, so none tests C12; X4 substrate only; §4 exploratory costs) to `docs/lab/paper/argument-nodes/C12.md`
- [X] T007 [US1] Fill `specs/rp-129-c12-argument/trace.md`: one row per sentence of the node; 0 untraced

## Phase 4: User Story 2 - Edges (P2)

**Goal**: each edge has target, relation and one-line justification; no circular support.
**Independent test**: contract acceptance item 1 and spec SC-005.

- [X] T008 [US2] Add Edges per research D5 to `docs/lab/paper/argument-nodes/C12.md` (qualifies C04, C05, C06; depends on C09; depends on C11; depends on C10; contract relations only), each marked proposed, and the line "Check: review-round6-C12 — revise, applied; closed (adversarial-review.md, Round 2 (node checks)) [updated 2026-12-03]"

## Phase 5: Polish

- [X] T009 Run quickstart checks in `specs/rp-129-c12-argument/quickstart.md` (fields 6, words <= 275, trace complete, prohibited phrases absent, `argument-map.md` unedited)
- [X] T010 Record status "implemented, awaiting adversarial check" in `specs/rp-129-c12-argument/trace.md`; leave `checklists/argument.md` open for the reviewer

## Dependencies

- RP-082..RP-085 → Phase 1 → Phase 2 → US1 (T004 → T005 → T006 → T007) → US2 (T008) → Polish. All node writes are to one file: sequential.

## Parallel example

- T001 and T002 (reading) together.

## Implementation strategy

MVP = US1 (node without edges is not mergeable, so US2 follows immediately). Reopen the node if any C12 reason changes at re-review.

## Phase 6: Convergence

- [X] T011 Restate the rebuttal "billable LLM calls lack idempotency guarantees" as a design fact about the providers MidiGenesis uses (documentation, not literature) or drop it in `docs/lab/paper/argument-nodes/C12.md` per FR-003 (contradicts)
- [X] T012 Rewrite Qualifiers: LLM evidence mostly 2026 preprints (several single-author); R2 measures serving latency, not spend; R3 measures tool side effects, not billing; no music tools per FR-001 / review node_review (partial)
- [X] T013 Add the false-success counter (a stop reason does not catch a false completion; state checks did) and name Exactly-Once keys (28% to 4%) without the "pending" marker in the counterargument/response per FR-004 (missing)
- [X] T014 Cite Exactly-Once or Verified Tool Calls in Warrant R3 with "tool side effects" as the limit, and say "two independent groups" per FR-003 (partial)
- [X] T015 Align the Claim with "predictable and visible", drop all "pending" markers, keep <= 275 words per FR-006 / FR-009 (partial)
- [X] T016 Adopt the reviewer's `revised_claim` in `docs/lab/paper/evidence/literature/C12.json`, fix the stale "two works only" in `gaps` (add: no study tests reservation or no-resend for LLM billing; R3 LLM-agent evidence from two groups), log both in `wording_log` per plan D1 (missing)
- [X] T017 Update `specs/rp-129-c12-argument/trace.md` for the revised node per plan: trace (partial)

## Phase 7: Convergence

- [X] T018 Adopt the red team's proposed claim wording as `revised_claim` in `docs/lab/paper/evidence/literature/C12.json` ("bound LLM spend by construction", "mechanically detectable incompleteness", cost in completion and throughput, no net predictability gain measured) with a `wording_log` entry citing RP-149 per FR-006 / redteam-C12 claim_verdict "narrow" (contradicts)
- [X] T019 Rewrite the node Claim to the narrowed wording (spend bounded by construction; mechanically detectable incompleteness visible; normal-but-incomplete runs not revealed; no net gain measured) in `docs/lab/paper/argument-nodes/C12.md` per FR-001 / FR-006 (contradicts)
- [X] T020 Replace the node's strongest counterargument with the red team's (spend predictability bought with completion predictability: 95-100% truncation at 2k-8k, multi-call throttling, incidents every ~2 days, normal-ending incompleteness; no net gain measured) and give the honest answer (conceded; spend bounded by construction, completion cost unmeasured); mark merged-only facts "(pending re-review)" per FR-004 / FR-009 / redteam-C12 strongest_counterargument (contradicts)
- [X] T021 Align Warrant and Qualifiers with the narrowed reasons (R1 truncation cost; R2 serving not spend; R3 true by construction; R4 mechanical terminations only) per FR-002 / FR-003 (partial)
- [X] T022 Update the C12.json `counterargument` field to the red team's strongest counterargument with the answer, logged in `wording_log` per FR-004 (partial)
- [X] T023 Keep the node <= 275 words (target 250) and set Check to "red team RP-149 answered; pending re-review" per FR-006 (partial)
- [X] T024 Append a red-team RP-149 section to `specs/rp-129-c12-argument/trace.md` (claim change, counterargument, word count) per plan: trace (missing)

## Phase 8: Convergence

- [X] T025 Align the node Claim with `revised_claim`: add "unresolved dispatch" to the visible list and "throughput" to the cost per review-round4-C12 node_review / FR-001 (partial)
- [X] T026 Replace the node's counterargument with the reviewer's `proposed_counterargument_line` (4B reasoner's AIME calls, unless an answer was forced; incidents every two days at the median) per review-round4-C12 node_review / FR-004 (contradicts)
- [X] T027 Remove both "(pending re-review)" tags and set Check to "round-4 re-review applied"; keep the node <= 275 words per FR-006 / FR-009 (contradicts)
- [X] T028 Align the C12.json `counterargument` with round 4 ("unless an answer was forced", "at the median", ECT as unseen faults) and log it in `wording_log` per FR-004 (partial)
- [X] T029 Add a claim-level `redteam_response` (CL-01..) with `answer_type` for the red team's claim verdict, strongest counterargument and proposed claim wording per reconcile brief answer codes (missing)
- [X] T030 Append a round-4 section to `specs/rp-129-c12-argument/trace.md` (changes, word count) per plan: trace (missing)

## Phase 9: Convergence

- [X] T031 Replace the node counterargument's Budget Internalization clause with the reviewer's wording ("hard caps cut off 95-100% of a 4B reasoner's AIME calls at 2k-8k tokens, and forcing an answer at the cap recovered only part (Budget Internalization)") per review-round5-C12 node_review / FR-004 (contradicts)
- [X] T032 Apply the same forcing fix to the C12.json `counterargument` ("... at 2k-8k tokens, with forcing an answer at the cap recovering only part, Budget Internalization ...") with a wording_log entry per review-round5-C12 claim_wording (contradicts)
- [X] T033 Fix the node Edges: mark the unreciprocated C05, C06 and C09 edges "(unreciprocated)" and align the C10 relation with C10's "qualifies C12" per review-round5-C12 node_review (contradicts)
- [X] T034 Set Check to "round-5 re-review applied" and keep the node <= 275 words per FR-006 (partial)
- [X] T035 Append a round-5 section to `specs/rp-129-c12-argument/trace.md` (changes, word count) per plan: trace (missing)

## Phase 10: Code alignment (paper-code-mismatches item(s) 2, 2026-12-03)

**Goal**: paper text for C12 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T036 Verify the code facts of paper-code-mismatches item(s) 2 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/workspace/retry_policy.cpp:60-63, :94; include/midigenesis/workspace/retry_policy.h:45; runWithRetryPolicy called only from tests
- [X] T037 Correct `docs/lab/paper/evidence/literature/C12.json` to match the code, neutrally and without product promises: C12-R3 `argument_note`, `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T038 Correct `docs/lab/paper/argument-nodes/C12.md`: Warrant R3: shipped paths never auto-resend uncertain calls; tests-only 5xx policy (<= 275 words, whole file); shorten fields, never drop them
- [X] T039 Correct the shared paper text that states the same thing: manuscript.md §3.4 retry sentence
- [X] T040 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C12.json` parses

## Phase 11: Convergence

- [X] T041 Add a row to `trace.md` for the code-alignment C12 node change: Warrant R3 sentence (shipped paths never auto-resend uncertain calls; a tests-only policy retries 5xx twice), sourced to lit/C12.json C12-R3 argument_note and gaps (code alignment; src/workspace/retry_policy.cpp:60-63, :94), so every node sentence stays traced per quickstart trace audit (partial)

## Phase 12: Convergence

- [X] T042 `lit/C12.json` counterargument and node Strongest counterargument: "recovering little on AIME and most on GPQA" / "recovered little on AIME, most on GPQA" verbatim, with a wording_log entry per review-round6-C12 W1d / node_review (contradicts)
- [X] T043 Node Warrant R3: "(a tests-only policy retries HTTP 500/502/503 twice)" per review-round6-C12 W3 (contradicts)
- [X] T044 Node Check: "round-6 re-review applied"; node <= 275 words (state the counting rule) per review-round6-C12 W6 (partial)
- [X] T045 Add claim-level redteam_response item CL-04 (answer_type c) answering the round-6 review findings (1)-(5) per reconcile brief answer codes (missing)
- [X] T046 Append a round-6 section to `specs/rp-129-c12-argument/trace.md` (changed node sentences, sources, word count, counts per reason) per plan: trace (missing)

## Phase 13: Joining clause in the Warrant (RP-002 FR-002, 2026-12-03)

**Goal**: the Warrant says how the four reasons together reach the claim (RP-002 FR-002, "Checklist review 2026-12-03" clarification), with no new fact and no claim stronger than Claim (final). **Independent test**: the Warrant ends with one joining clause naming R1-R4; the six fields are <= 275 words by the RP-002 counting rule (whitespace tokens of the six bulleted fields with bold labels; heading, Open items and Check excluded).

- [X] T047 Node Warrant: reasons restated as "claim (Rn: sources)" and one closing "So, jointly, caller caps and shares bound spend (R1-R2), shipped paths never auto-resend uncertain calls (R3; a tests-only policy retries HTTP 500/502/503 twice), and stop reasons expose incompleteness (R4)" replaces the R3-only "so" — done
- [X] T048 Node Edges: remove stale "(C05, C06 unreciprocated)" and "(records; unreciprocated)" (C05, C06, C09 now state the edges; RP-002 T054/T055); append a trace.md section; six fields 260 -> 271 words — done
- [X] T049 Run `python -I scripts/quality_gate.py scan` (T10 clean) and the RP-002 word count — done

## Phase 14: Joining-clause review (independent reviewer, 2026-12-03)

**Goal**: the Warrant's joining clause follows from the four reasons in lit/C12.json (revised_claim, revised_text, argument_note), adds no fact, is no stronger than Claim (final), says how the reasons together reach the claim (RP-002 FR-002) and reads as a plain sentence. **Independent test**: the clause below is in the node; six fields <= 275 by the RP-002 rule.

- [X] T050 Node Warrant joining clause: "So, jointly, ... stop reasons expose incompleteness (R4)." -> "Jointly, ... stop reasons expose detectable incompleteness (R4)." (Claim (final) and C12-R4 limit it to mechanically detectable incompleteness; tests-only retry note kept per review-round6-C12 W3; word-neutral; node 271) — done
- [X] T051 Run the RP-002 word count and `python -I scripts/quality_gate.py scan` — done
- [X] T052 Trace the new joining clause: trace.md row under "Joining-clause review (independent reviewer, 2026-12-03)" — done

## Phase 15: Convergence

- [X] T053 Replace quickstart step 3 (whole-file `split()`, prints 291 > 275) with the RP-002 six-field one-liner (six field lines, bold labels included; heading, bullet markers and Check line excluded), with a dated note, per SC-003 and contracts/node.md item 2 (contradicts) — done: quickstart step 3 runs the RP-002 one-liner (prints '6 271') with a dated note
- [X] T054 Restyle the C12 node Check line ("round-6 re-review applied") to the recorded form "- **Check:** review-round6-C12 — revise, applied; closed (adversarial-review.md, Round 2 (node checks))" (outside the word count) and update the contracts/node.md and data-model.md Check rows ("review-round6-C12 — revise, applied; closed (adversarial-review.md, Round 2 (node checks)) [updated 2026-12-03]") with dated notes, per rp-002 FR-007 and contracts/node.md (partial) — open: the C12 node edit was not in this pass's node touch-ups (lead decision) — done: node Check line in the recorded form (lead, 2026-12-03)
