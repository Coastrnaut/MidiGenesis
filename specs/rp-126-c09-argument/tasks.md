# Tasks: Argument node C09 (RP-126)

**Input**: Design documents from `specs/rp-126-c09-argument/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-070..RP-073 are implemented (their reason texts and
notes are final in `docs/lab/paper/evidence/literature/C09.json`).

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-126-c09-argument`,
`SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup

- [X] T001 Confirm the converge sections of `specs/rp-070-c09-r1-evidence/tasks.md` .. `specs/rp-073-c09-r4-evidence/tasks.md` report "implemented, awaiting re-review" or "implemented, no change" (either is acceptable); otherwise stop
- [X] T002 Create directory `docs/lab/paper/argument-nodes/` if missing (do not touch `docs/lab/paper/argument-map.md`)

## Phase 2: Foundational

- [X] T003 Extract from `docs/lab/paper/evidence/literature/C09.json` the `revised_claim`, each reason's `revised_text`/`text` and `argument_note`, and which links are counted (matrix) vs "awaiting re-review", into scratch `sk-c09/rp126-inputs.md`
- [X] T004 [P] Extract the C09 entry of `docs/lab/paper/counterarguments.md`, the X1 and X4 results and the X4 scope sentence from `docs/lab/paper/experiments.md`, and the P4 / C06 → C09 lines of `docs/lab/paper/argument-map.md` into `sk-c09/rp126-inputs.md`

## Phase 3: User Story 1 - Complete C09 node (P1)

**Goal**: six-field block per `specs/rp-126-c09-argument/contracts/node.md`.
**Independent test**: quickstart steps 1-5.

- [X] T005 [US1] Write `docs/lab/paper/argument-nodes/C09.md` with heading `### C09 (RP-126) - Versioned persistence, recoverability and provenance` and fields Claim (final) per research D1 (storage-stack proviso, fault injection, workspace-only provenance), Warrant per D2 ("C09, because R1 ...; R2 ...; R3 ...; R4 ... Together ..."), Qualifiers (R1 and R4 by analogy; R2 and R3 qualitative music support from MOODS, SHARP, IteraSong without measured fidelity or persistence under failure; Linux file-system studies plus one NTFS result)
- [X] T006 [US1] Add Strongest counterargument (C09 register entry) with **Response:** partial concession per research D3 (crash recovery is an engine property to verify by fault injection, Zheng et al., Pillai et al.; reconstruction and isolation come from the history; provenance scope conceded) in `docs/lab/paper/argument-nodes/C09.md`
- [X] T007 [US1] Add Experiments per research D4 in `docs/lab/paper/argument-nodes/C09.md`: no X tests recovery, reconstruction, branching or archive transfer (X4 scope); X4 stale-revision refusals 80/80 with state unchanged as a neighbouring C07 property; X1 72/72 and 60/60 byte-identical regeneration as a C20 property
- [X] T008 [US1] Mark statements resting on merged links awaiting re-review "(pending re-review)" and ensure each also cites a counted link, in `docs/lab/paper/argument-nodes/C09.md`

## Phase 4: User Story 2 - Edges (P2)

**Independent test**: quickstart step 2 (Edges field) and contract item 6.

- [X] T009 [US2] Add Edges in `docs/lab/paper/argument-nodes/C09.md` per research D5: supports C06 (rollback of a damaging round); depends on C07 (commits produce the versions; shared Gray / Haerder-Reuter / Pillai sources disclosed, not independent); supports C20 (recorded, reconstructable state); supports C19 (change history as provenance); each "proposed, for the lead's thesis step"
- [X] T010 [US2] Add the line `- **Check:** pending adversarial check (lead)` in `docs/lab/paper/argument-nodes/C09.md`

## Phase 5: Polish

- [X] T011 Run quickstart checks in `specs/rp-126-c09-argument/quickstart.md` (6 fields, words <= 275, no guarantee claims, argument-map.md untouched) and the sentence-by-sentence trace audit, recording the trace table in `sk-c09/rp126-trace.md`
- [X] T012 Trim to about 250 words if over, keeping all six fields, in `docs/lab/paper/argument-nodes/C09.md`

## Dependencies

Setup → Foundational → US1 → US2 → Polish. T003 and T004 can run in parallel (different sources).

## Implementation strategy

MVP = US1 (claim, warrant, qualifiers, counterargument, experiments); then edges; then audit and trim.

## Phase 6: Convergence

Status: implemented, awaiting the lead's adversarial check (2026-12-03). Node `docs/lab/paper/argument-nodes/C09.md`:
six fields; 273 words by `wc -w` including markup (hard limit 275, target about 250); 0 untraced statements (trace
table in scratch `sk-c09/rp126-trace.md`); 0 guarantee claims; merged links (Hentschel, Rebello) marked "pending
re-review" and paired with counted or reviewed works; shared Gray / Haerder-Reuter / Pillai sources disclosed in
Edges; C09 → C19 kept as a new, proposed edge (lead decision 5); `argument-map.md` untouched.

- [X] T013 Trim `docs/lab/paper/argument-nodes/C09.md` toward about 250 words if the lead's adversarial check asks for it, keeping all six fields, per SC-003 (partial)

## Phase 7: Convergence

Source: round-3 independent re-review `docs/lab/paper/evidence/literature/review-round3-C09.json` (node acceptable after the Hentschel,
pending-marker and edge fixes). Red team RP-146 attacks C09 later.

- [X] T014 Replace the Hentschel qualifier in `docs/lab/paper/argument-nodes/C09.md` with the reviewer's wording (versioned score-corpus releases, reuse untested; not counted) per FR-009 (contradicts)
- [X] T015 In the Response of `docs/lab/paper/argument-nodes/C09.md`, drop "pending re-review" on Rebello et al. (none of five stores survived failed fsyncs) and state that the MidiGenesis save path has not been fault-injected per FR-003/FR-006 (partial)
- [X] T016 Reword the edges in `docs/lab/paper/argument-nodes/C09.md`: "shares premises with C07" (R1 rests on the Gray, Haerder-Reuter, Pillai sources C07-R2 counts; count once); C20 narrowed to auditability, not repeatability; C19 scoped to in-workspace changes, nothing about outside works (or dropped) per FR-011 (contradicts)
- [X] T017 Recount `docs/lab/paper/argument-nodes/C09.md` and keep it at or under 275 words per SC-003 (partial)

## Phase 8: Convergence

Source: red team RP-146 `docs/lab/paper/evidence/literature/redteam-C09.json` claim level (claim_verdict narrow, strongest_counterargument,
proposed_claim_wording) and the per-reason answers now recorded in `docs/lab/paper/evidence/literature/C09.json` (RP-070..RP-073 Phase
9/8/9/9). The node may not close while a red-team finding is unanswered (ledger acceptance).

- [X] T018 Replace `revised_claim` in `docs/lab/paper/evidence/literature/C09.json` with a design-rationale claim scoped to stored score data (recovery to the last committed state, exact restoration, isolation and promotion, data-only transfer), naming the measured failure rates and the tested/untested MidiGenesis scope, with a `wording_log` entry citing RP-146, per RP-146 claim_verdict and proposed_claim_wording (contradicts)
- [X] T019 Replace `counterargument` in `docs/lab/paper/evidence/literature/C09.json` with the red team's strongest counterargument (mechanisms the measured literature finds unreliable; no MidiGenesis measurement) and the honest answer, per RP-146 strongest_counterargument and FR-004 (contradicts)
- [X] T020 Update `gaps` in `docs/lab/paper/evidence/literature/C09.json` with the RP-146 merges awaiting re-review, the per-reason counts and the engineering tests vs missing measurements, per RP-146 and FR-009 (partial)
- [X] T021 Rewrite `docs/lab/paper/argument-nodes/C09.md`: final claim as design rationale; warrant with narrowed R1-R4; qualifiers with counts and pending items marked "(pending re-review)"; counterargument field states the red team's strongest counterargument and the honest answer; experiments (no X tests recovery, restoration, branching or transfer; engineering tests are not experiments); edges; at most 275 words (target 250) per FR-001..FR-011, SC-003, SC-004 and RP-146 (contradicts)
- [X] T022 Self-audit the node: every factual statement traces to a counted link, a merged item marked pending, or an engineering test record; word count recorded per SC-002 and SC-003 (partial)

## Phase 9: Convergence

Source: independent round-4 re-review `docs/lab/paper/evidence/literature/review-round4-C09.json` (claim_wording, node_review,
engineering_citation_audit) after the RP-070..073 round-4 fixes.

- [X] T023 Fix `revised_claim` in `docs/lab/paper/evidence/literature/C09.json`: "under 10% of commits buildable in half of 80 Java projects" -> "in half of 79 re-built Java projects"; add the R4 schema condition (reading the archive tables needs the MidiGenesis schema); `wording_log` entry citing review round 4 per review-round4 claim_wording.revised_claim_issue (1, 4) (contradicts)
- [X] T024 Fix the claim `counterargument`: "fewer than 10% of past commits buildable in half of 80 projects" -> "half of 79 re-built Java projects" per review-round4 claim_wording.revised_claim_issue (1) (contradicts)
- [X] T025 Rewrite `docs/lab/paper/argument-nodes/C09.md`: Ryan "(expert Delphi, formats only)"; drop every "(pending re-review)" and "RP-146 merges pending re-review"; build figure "under 10% of commits buildable in half of 79 Java projects"; Qualifiers add "R4 needs the MidiGenesis schema to read the tables" and "re-executing code or environments" instead of "executable archives"; C07 edge "Gray, Haerder-Reuter; Pillai contrary in both; count once"; Check line updated; at most 275 words per review-round4 node_review.issues and FR-001..FR-011 (contradicts)
- [X] T026 Self-audit the node and claim fields against the counted links (R1 2/0, R2 5/3, R3 4/2, R4 3/0) and record the word count per SC-002 and SC-003 (partial)

## Phase 10: Convergence

Source: independent round-5 re-review `docs/lab/paper/evidence/literature/review-round5-C09.json` after the round-4 fixes (commit 51f0ead5).

- [X] T027 Add a claim-level `redteam_response` with CL-01 (claim_verdict narrow, b), CL-02 (strongest_counterargument, c) and CL-03 (proposed_claim_wording, b) to `docs/lab/paper/evidence/literature/C09.json` per review-round5 redteam_response_audit.proposed_answer_types.claim-level (missing)
- [X] T028 Align `revised_claim` and the node Qualifiers with the R4 schema fix ("interpreting" the tables needs the MidiGenesis schema; word-neutral) and log the claim change in `wording_log` per review-round5 argument_notes[C09-R4] (contradicts)
- [X] T029 Update the node Check line to "round-5 re-review applied; lead re-check pending"; keep the node at most 275 words (whole-file `wc -w`, the rule of earlier rounds); decide the optional '20% (same-agent)' counterargument wording without weakening the stated counterargument per review-round5 node_review.issues (partial)
- [X] T030 Self-audit: counts unchanged (R1 2/0, R2 5/3, R3 4/2, R4 3/0) by simulating tools/integrate.py; every link keeps source_url/access/sha256 as before; record in trace.md per SC-002, SC-003 (partial)

## Phase 11: Convergence (RP-002 FR-002 joining clause, 2026-12-03)

- [X] T031 Add a joining clause to the C09 Warrant in docs/lab/paper/argument-nodes/C09.md saying how R1-R4 together reach the claim: "Jointly, each reason gives one designed property, under its named conditions; R2 also limits history to changes, not causes." (R1 recover, R2 restore, R3 isolate, R4 transfer = the claim's four designed properties; Qualifiers give the conditions; R2 argument_note 'history is not causal provenance' = 'history records workspace changes, not causes'); nothing stronger than Claim (final), no new facts, per specs/rp-002-argument-nodes/spec.md FR-002 and its 'Checklist review 2026-12-03' clarification (missing)
- [X] T032 Keep the six fields <= 275 words by the RP-002 count (node_words.py): no trim needed; also C07 edge corrected to 'Gray, Haerder-Reuter; count once; Pillai contrary in both' (Pillai is counted once as contrary per review-round4-C09 and round-5 node_review; C07 concedes Pillai as storage bugs); 252 -> 274 (partial)

## Phase 12: Node Check line and edge status (RP-002 T057, T042; 2026-12-03)

- [X] T033 Node Check line (outside the word count): "Check: round-5 re-review applied; lead re-check pending" -> "Check: review-round5-C09 — revise, fixes applied; closed (adversarial-review.md, Round 2 (node checks))", from docs/lab/paper/adversarial-review.md "Round 2 (node checks)" — done

## Phase 13: Convergence

- [X] T034 Replace the whole-file `wc -w` word rule (spec.md Assumptions "FR-006 (word limit counted with `wc -w` on the whole file)"; contracts/node.md acceptance 2 "counted over the whole block") by the RP-002 rule (six field lines, bold labels included; heading, bullet markers and Check excluded; hard limit 275) with a dated note: the node is 274 by the RP-002 rule but 297 by whole-file `wc -w`, per FR-006 and contracts/node.md acceptance 2 (contradicts) — done: spec.md Assumptions FR-006 parenthesis and contracts/node.md acceptance 2 now state the RP-002 rule with dated notes (274 vs 297 whole-file); trace.md got a closing note that its earlier counts used whole-file wc -w

## Phase 14: Convergence

- [X] T035 Replace quickstart step 3 (whole-file `split()`, 297 > 275) with the RP-002 six-field count, and the data-model/contract Check rows ("pending adversarial check (lead)") with the recorded form the node carries, with dated notes, per FR-006 and contracts/node.md (contradicts) — done: quickstart step 3 runs the RP-002 one-liner (prints '6 274'); data-model and contract Check rows give the recorded form with dated notes
