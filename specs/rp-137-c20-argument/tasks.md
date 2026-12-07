# Tasks: Argument node C20 (RP-137)

**Input**: specs/rp-137-c20-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c20-node.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/`. Scratch:
`<scratch>/sk-c20/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" and after RP-114..RP-117 reach "implemented, awaiting
re-review" (FR-008). Writes only to argument-nodes/C20.md and this feature directory; argument-map.md, the ledger and
git are not touched (FR-001, FR-009).

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Snapshot the C20 rows of claim-evidence-matrix.csv (counted links per reason) and the C20 entries of counterarguments.md, experiments.md (X1-X7) and deviations.md (8, 9) to sk-c20/node-inputs.md
- [X] T002 [P] Record whether lit/redteam-C20.json exists and, if so, list its finding ids in sk-c20/node-inputs.md
- [X] T003 [P] List every mention of C20 in argument-nodes/C01.md, C03.md, C07.md, C08.md, C09.md, C11.md, C14.md, C19.md with the stated relation in sk-c20/node-inputs.md

## Phase 2: Foundational (blocking)

- [X] T004 Confirm "proceed" and that RP-114..RP-117 tasks.md end "implemented, awaiting re-review"; re-read lit/C20.json (revised claim text, argument notes, merged entries and their "revision": 3 marks) into sk-c20/node-inputs.md

## Phase 3: User Story 1 - A reader sees what "reproducible instrument" covers and what it does not (P1)

Goal: a six-field node, at most 275 words, every statement traced.

Independent test: quickstart.md steps 1-3; contract items 1-4; SC-001..SC-004.

- [X] T005 [US1] Write docs/lab/paper/argument-nodes/C20.md in the existing node style: heading `### C20 (RP-137) - <short title>`, six bold fields in order (final wording; warrant; qualifiers; strongest counterargument with rebuttal or concession; experiments; edges) and a "**Check:**" line
- [X] T006 [US1] Final wording: the revised claim from lit/C20.json, with "hybrid" dropped or limited so no LLM-dependent output is called reproducible (FR-016), in docs/lab/paper/argument-nodes/C20.md
- [X] T007 [US1] Warrant in "C20, because R1-R4 ..." form naming the joint entailment (repeat, compare, delimit, inspect), counting Musgrave et al. once across R2 and R3; merged-not-re-reviewed links only marked "provisional" and never sole support (FR-010), in docs/lab/paper/argument-nodes/C20.md
- [X] T008 [US1] Qualifiers: deterministic offline path only; one machine and build for X1; nondeterminism, data and seed variance outside scope; R2 shortfall stated if RP-115 stayed below 3 links, in docs/lab/paper/argument-nodes/C20.md
- [X] T009 [US1] Counterargument: the register lead entry ("openness necessary, not sufficient") conceded through scope, residual rebutted with X1 and R1, unless a red-team finding defeats more reasons (then that finding), in docs/lab/paper/argument-nodes/C20.md
- [X] T010 [US1] Experiments: X1 (72/72 and 60/60 byte-identical; one machine, fixed build, input and seed, no perturbation; preregistered), X7 as R3 instance, X5 as R4 instance, deviations 8 and 9 conceded (FR-015); X2/X3/X4/X6 not cited, in docs/lab/paper/argument-nodes/C20.md
- [X] T011 [US1] Write the statement trace (one row per factual statement: statement, source file, entry id or link key) to specs/rp-137-c20-argument/trace.md
- [X] T012 [US1] Count words of the six fields (heading and Check line excluded); must be "at most 275"; trim if over; record the count in specs/rp-137-c20-argument/trace.md

## Phase 4: User Story 2 - Every red-team finding is answered (P1)

Independent test: quickstart.md step 4; contract item 5; SC-005.

- [X] T013 [US2] If lit/redteam-C20.json exists: add one answer row per finding id (rebut with evidence / narrow / concede / drop with reason) to specs/rp-137-c20-argument/trace.md and apply narrowings or concessions to docs/lab/paper/argument-nodes/C20.md; replace the counterargument if a finding defeats more reasons than the register entry
- [X] T014 [US2] If lit/redteam-C20.json is absent: set the Check line to "pending adversarial check (lead); awaiting RP-157 red-team findings" in docs/lab/paper/argument-nodes/C20.md and write "awaiting RP-157" in the answer table of specs/rp-137-c20-argument/trace.md

## Phase 5: User Story 3 - Edges are consistent with the combined thesis (P2)

Independent test: quickstart.md step 5; contract item 6; SC-006.

- [X] T015 [US3] Edges field: depends on C01; supported by C09; qualifies C11; related to C19 and C14; pillar P4 with C07, C08; each with relation, one-line justification and "confirmed" or "flagged for the lead" (C03 flagged if its relation is unclear), in docs/lab/paper/argument-nodes/C20.md
- [X] T016 [US3] Compare each edge with the T003 mentions; list contradictions as "flagged for the lead" in specs/rp-137-c20-argument/trace.md

## Phase 6: Polish

- [X] T017 Re-count words after T013-T015 edits (at most 275) and re-check 0 untraced statements in specs/rp-137-c20-argument/trace.md
- [X] T018 Run quickstart.md steps 1-6 and append results under "Results" in specs/rp-137-c20-argument/quickstart.md; end the feature "implemented, blocked on RP-157" if T014 applied (FR-017), else "implemented, awaiting adversarial check (lead)"

## Dependencies

- Phase 1 → Phase 2 (proceed; RP-114..RP-117 implemented) → US1 → US2 → US3 → Polish.
- T006-T010 edit one file in sequence; T011-T012 need T005-T010. T013 or T014 (exactly one) after T012.

## Parallel example

- T002 and T003 read different files and can run beside T001.

## Implementation strategy

MVP: US1 (node with trace). Then US2 (red-team answers or the pending mark) and US3 (edges). The adversarial check and
manuscript update belong to the lead.

## Phase 7: Convergence

- [X] T019 When lit/redteam-C20.json exists (RP-157), answer every finding id in specs/rp-137-c20-argument/trace.md (rebut with evidence, narrow, concede or drop), apply narrowings and concessions to docs/lab/paper/argument-nodes/C20.md within 275 words, replace the counterargument if a finding defeats more reasons, and update the Check line per FR-013/FR-017 (missing)
- [X] T020 At the T019 rewrite, add a short justification to each edge in docs/lab/paper/argument-nodes/C20.md (now kept only in trace.md rows 18-24 because of the word limit), or record the lead's acceptance of the trace as the justification, per SC-006 (partial)
- [X] T021 After the lead's re-review of the RP-114..RP-117 merges, update the provisional markers and counts in docs/lab/paper/argument-nodes/C20.md (Qualifiers; counterargument) per FR-010 and spec Edge Cases (partial)

## Phase 8: Convergence

- [X] T022 Set lit/C20.json revised_claim from the RP-157 proposed_claim_wording with cross-run measured on one machine (X1) and cross-machine hashes proposed, rewrite the claim-level counterargument around the red team's strongest counterargument (Ouyang, Atil, Chen-Zaharia-Zou, Kapoor-Narayanan; no cross-machine measurement), add a claim-level redteam_response (CL-01.. for claim_verdict, strongest_counterargument, proposed_claim_wording and each claim_level_evidence item) and a wording_log entry citing RP-157, per FR-013 and FR-016 (missing)
- [X] T023 Validate lit/C20.json (parses; reasons unchanged by this feature), count the node's words (at most 275) and confirm every RP-157 finding id has a row in the trace.md answer table, per SC-003 and SC-005 (missing)

## Phase 9: Convergence

- [X] T024 Replace the node Warrant with the review-round3-C20 word-neutral text (R1 adds Malka; R2 adds mirdata, Six and attributes repeated seeds to Henderson; R3 names Sturm and the condition from Pawel; R4 Pineau, Raff, Six), per FR-004 and review-round3-C20 node_review issues 1-2 (contradicts)
- [X] T025 Replace the node Response with "conceded in scope; what remains is a re-runnable realisation and scoring path (one machine, one build)", per FR-006 and review-round3-C20 node_review issue 3 (contradicts)
- [X] T026 Replace the node Qualifiers (drop "RP-157 merges pending re-review"; Gundersen 2022; Chen 2022) and update the Check line, completing T021, per FR-010 and review-round3-C20 node_review issue 4 (partial)
- [X] T027 End the node Edges with "related to C14 via X7 (flagged); justifications: trace.md" and state the P4 basis (argument-map.md P4) in trace.md row 24; record the argument-map.md line 32 "reproducible" conflict in trace.md as flagged for the lead (no argument-map edit), per SC-006 and review-round3-C20 node_review issue 5 (partial)
- [X] T028 Scope the last sentence of lit/C20.json counterargument to "on one machine and one build (X1, research-authored fixtures, not recorded LLM plans)", with a wording_log entry, per FR-005 and review-round3-C20 claim_wording.counterargument_field (partial)
- [X] T029 Rewrite lit/C20.json gaps to the round-3 state (MARBLE indirect partial; counts R1 4/3, R2 4/4, R3 4/4, R4 6/2; no music-generation reproducibility study found), per FR-004 and review-round3-C20 claim_wording.gaps_field (partial)
- [X] T030 Update trace.md (word count, rows 3-8, 12-13, 24, answer table rows C20-R4-03 and C20-R4-13, round-3 section) and validate: node <=275 words, C20.json parses, reasons unchanged by this feature, per FR-007, FR-014, SC-003 (partial)

## Phase 10: Convergence

- [X] T031 Tighten the lit/C20.json counterargument's last sentence to "so that differences between LLM runs can be separated from realisation, to the extent the plans take the deterministic path X1 tested (one machine, one build; fixtures and briefs, not recorded LLM plans)", with a wording_log entry and claim-level round4_review_response, per FR-005 and review-round4-C20 claim_wording (partial)
- [X] T032 In argument-nodes/C20.md replace the Check line with "review-round4-C20 confirmed round-3 fixes" and "Chen 2022" with "Chen et al. 2022", keeping at most 275 words, per FR-007, FR-010 and review-round4-C20 node_review (partial)
- [X] T033 Extend the trace.md lead flag to argument-map.md lines 27, 32-33 and 69 and update the word count, per SC-006 and review-round4-C20 node_review (partial)

## Phase 11: Code alignment (paper-code-mismatches item(s) 4, 16, 2026-12-03)

**Goal**: paper text for C20 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T034 Verify the code facts of paper-code-mismatches item(s) 4, 16 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: include/midigenesis/workspace/transcripts.h:40, src/workspace/transcripts.cpp:64 (hashes by default, transcripts opt-in); .github/workflows/windows-ci.yml (windows-2022, vs2022 presets) vs CMakePresets.json (VS 2026); artifact-manifest.json compiler without version
- [X] T035 Correct `docs/lab/paper/evidence/literature/C20.json` to match the code, neutrally and without product promises: `revised_claim` (what is recorded), `gaps` (CI cross-compiler signal, manifest compiler version); add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T036 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C20.json` parses

## Phase 12: Round-5 review (review-round5-C20, 2026-12-03)

**Goal**: gaps pointers and the node Check line are current. **Independent test**: gaps names review-round5-C20, store.h:265-289, transcripts.cpp:63-64 and deviations.md item 18; node <=275 words.

- [X] T037 In lit/C20.json gaps apply W4 (counts after review-round5-C20), W5 (store.h:265-289 transcript-free audit row; transcripts.cpp:63-64; verified at origin/main ef73eb90) and W6 ('(deviations.md item 18)'), with a wording_log entry carrying the previous wording, per FR-005 and review-round5-C20 W4-W6 (required)
- [X] T038 Replace the node Check line with "review-round5-C20 confirmed round-4 fixes and code alignment; Kapoor info-sheet wording fixed" (outside the word count), per FR-007 and review-round5-C20 W7 (optional)
- [X] T039 Add claim-level round5_review_response (answer_type per item, argument-map.md flag carried to the lead) and a round-5 section in trace.md with the node word count; run `python -I scripts/quality_gate.py scan`, per SC-006

## Phase 13: Checklist-review node fixes (2026-12-03)

**Goal**: the node meets its own feature spec after the checklist pass. **Independent test**: the six fields are <= 275 words by the stated count and every changed statement traces to a counted link, register entry or experiments.md.

- [X] T040 Node docs/lab/paper/argument-nodes/C20.md: replace 'takes over C01's repeatability' with 'depends on C01' (allowed relation); six fields <= 275 words (whitespace tokens of the six bulleted fields with bold labels; heading, open items, Sources and Check excluded) — done: Edges "depends on C01 (its repeatability and X1)"; 273 words
- [X] T041 Check read-only whether C01, C03, C09, C11 (and C14, C19, P4) state the edges reciprocally and mark each edge's status in the node; update trace.md rows 14, 18, 23, the departures notes and a checklist-review section — done: statuses in node (C03, C09, C11, C14, C19, C07, C08 reciprocated; C01 flagged); trace rows 14, 18, 23, departures and status table updated
- [X] T042 Run `python -I scripts/quality_gate.py scan` (T10 clean) — done: quality_gate scan 0 wording hits

## Phase 14: Legacy review-response answer codes (redteam-register, 2026-12-03)

**Goal**: every review-response item of C20 carries an answer_type (a rebuttal, b narrower scope, c concession, d drop or replace) matching the action actually taken. **Independent test**: integrate.py run on a scratch copy of docs/lab/paper lists 0 C20 findings without an answer type and still counts 366 links.

- [X] T043 Add `answer_type` to the 42 legacy items of lit/C20.json `round3_review_response` and `round4_review_response` (reason and claim level) after checking each response and action against the current field text and wording_log; where a later review round replaced the action, add `superseded_by` {round, action}; change no other field (verdict, access, source_url, cache_sha256, directness); add one wording_log entry "answer_type coded for 42 legacy review items"; keep indent 1, key order and the file's existing end-of-file state — done: 42 coded (c 41, d 1: Raff and Farris dropped), 4 superseded_by {round, action}; no trailing newline kept; semantic diff shows only answer_type/superseded_by keys and one wording_log entry added
- [X] T044 Run tools/integrate.py on a scratch copy of docs/lab/paper (not in the repo): C20 shows 0 review items without an answer type and the counted-link total is unchanged (366); check `git diff --stat` adds lines only; run `python -I scripts/quality_gate.py scan` (T10 clean) — done: C20 review-response 51 items, no answer_type 0; counted 366; no unknown shapes; diff lines changed are only the trailing commas on the preceding `action` lines; quality_gate scan 0 wording hits

## Phase 15: Joining clause in the Warrant (RP-002 FR-002, 2026-12-03)

**Goal**: the Warrant says how the four reasons together reach the claim (RP-002 FR-002, "Checklist review 2026-12-03" clarification), with no new fact and no claim stronger than Claim (final). **Independent test**: the Warrant ends with one joining clause naming R1-R4; the six fields are <= 275 words by the RP-002 counting rule (whitespace tokens of the six bulleted fields with bold labels; heading, Open items and Check excluded).

- [X] T045 Node Warrant: add "Jointly, R1-R2 make the path re-executable, R3-R4 inspectable." from C20-R1..R4 revised_text and revised_claim; no trims; lit/C20.json not edited — done
- [X] T046 Node Edges label "Edges" (was "Edges (proposed)"; every edge reciprocated, RP-002 T054/T055); trace.md rows J1-J2; six fields 268 -> 275 words — done
- [X] T047 Run `python -I scripts/quality_gate.py scan` (T10 clean) and the RP-002 word count — done

## Phase 16: Convergence

- [X] T048 Update the data-model field label "Edges (proposed)" to the node's "Edges" (T046), with a dated note, per FR-011 (contradicts) — done: data-model names **Edges** with a dated note
- [X] T049 Restyle the C20 node Check line ("RP-157 findings answered (trace.md); review-round5-C20 confirmed ...") to the recorded form "- **Check:** review-round5-C20 — revise, applied; closed (adversarial-review.md, Round 2 (node checks))" (detail can move to trace.md), outside the word count, per rp-002 FR-007 (partial) — open: the C20 node edit was not in this pass's node touch-ups (lead decision) — done: node Check line in the recorded form (lead, 2026-12-03)
