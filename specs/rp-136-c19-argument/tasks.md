# Tasks: Argument node C19 (RP-136)

**Input**: specs/rp-136-c19-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c19-node.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/`. Scratch work goes in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c19/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: starts only after the lead's "proceed" and after RP-110..RP-113 are implemented (FR-008). Writes only
argument-nodes/C19.md, specs/rp-136-c19-argument/trace.md and this feature's quickstart Results; no argument-map.md,
manuscript or ledger edits; no git writes (FR-001, FR-009, FR-014).

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Confirm RP-110..RP-113 tasks are complete (their quickstart Results exist) in specs/rp-110-c19-r1-evidence/quickstart.md .. specs/rp-113-c19-r4-evidence/quickstart.md
- [X] T002 [P] Re-read the final lit/C19.json: revised claim, each reason's revised_text, argument_note, links (counted vs merged with "revision": 3, awaiting re-review), contrary entries and any no_direct_search (C19-R1); list them in sk-c19/node-inputs.txt
- [X] T003 [P] Read the C19 rows of claim-evidence-matrix.csv as it stands now (counted links, directness), the C19 entry of counterarguments.md, the X1 and X4 results of experiments.md and the RQ19 arm status and excluded endpoints in preregistration.json; add them to sk-c19/node-inputs.txt

## Phase 2: Foundational (blocking)

- [X] T004 Create the trace table (statement → source: matrix row with counted True, counterarguments.md entry, experiments.md result, preregistration record, or merged link marked "provisional") with an empty statement column in specs/rp-136-c19-argument/trace.md
- [X] T005 Record the strongest counterargument by the rule "defeats the most reasons if true" (default: the register's false-assurance entry, spanning R2 and R4; alternatives touch only R1 or R3) in specs/rp-136-c19-argument/trace.md

## Phase 3: User Story 1 - what C19 allows and forbids concluding (P1)

Goal: docs/lab/paper/argument-nodes/C19.md holds the six fields, traced, at most 275 words.

Independent test: quickstart.md steps 1-4.

- [X] T006 [US1] Draft **Claim (final)** from the revised claim in lit/C19.json (overlap-risk assessment, not proof of originality; about 40 words or fewer) in sk-c19/c19-draft.md
- [X] T007 [US1] Draft **Warrant** as "C19, because R1-R4": R1 and R3 make the record auditable, R2 supplies the risk signal, R2's missing ground truth with R4 blocks reading a clean screen as originality or merit (research.md R2); R4 says "not a monotonic proxy" only if the RP-113 inverted-U links are counted, otherwise it rests on Ritchie, Peeperkorn et al. and Madison and Schiolde, in sk-c19/c19-draft.md
- [X] T008 [US1] Draft **Qualifiers**: counted provenance evidence is non-music (scientific workflows) and the music-score diff is not provenance; licensing evidence is dataset-level and present-and-verified only; screening error rates are untested here; no legal judgement, originality proof or aesthetic judgement is claimed (FR-012), in sk-c19/c19-draft.md
- [X] T009 [US1] Draft **Strongest counterargument** with Response: concede (the claim disclaims proof; a clean screen is relative to reference set and detector) and rebut the residual (a screen reported with reference set, detector and error is still an auditable risk signal; R1 and R3 records do not depend on similarity); Flexer and Daikoku et al. named only as "provisional (awaiting re-review)" if merged by RP-111, in sk-c19/c19-draft.md
- [X] T010 [US1] Draft **Experiments**: no X experiment measures screening error, the RQ19 arm is deferred and the preregistration excludes legal-originality and aesthetic endpoints (SC-004); X1 (72/72 and 60/60 byte-identical regenerations) and X4 (stale, locked and invalid edits refused 80/80 per class) cited only as substrate facts for R1's premise; X5-X7 not cited, in sk-c19/c19-draft.md
- [X] T011 [US1] Fill the trace table for every sentence of T006-T010; replace or mark "provisional" any sentence whose only support is a merged link awaiting re-review (FR-010); if an evidence feature dropped all its candidates, rest the sentence on counted links only, in specs/rp-136-c19-argument/trace.md

## Phase 4: User Story 2 - edges consistent with the thesis (P2)

Goal: Edges name relation, justification and status.

Independent test: SC-005; contract item on edges.

- [X] T012 [US2] Draft **Edges**: depends on C09 (versioned state holds edit-time provenance; flagged for the lead); related to C20 (traceable evidence and pinned artifacts; flagged for the lead); related to C13 (both set what may not be concluded; confirmed by argument-map.md); related to C18 (C18-R4 duplication screen; flagged for the lead); one-clause justification each, none circular (FR-013), in sk-c19/c19-draft.md and specs/rp-136-c19-argument/trace.md

## Phase 5: Polish

- [X] T013 Write the node with a `### C19 (RP-136) - <short title>` heading, the six bold-labelled fields in parent order (Claim (final), Warrant, Qualifiers, Strongest counterargument with Response, Experiments, Edges) and a final "**Check:** pending adversarial check (lead)" line (FR-011), to argument-nodes/C19.md
- [X] T014 Run quickstart.md steps 1-2 (six fields present, at most 275 words excluding heading and Check line); trim if over, in argument-nodes/C19.md
- [X] T015 Run quickstart.md steps 3-5 against specs/rp-136-c19-argument/trace.md; fix any untraced statement (SC-002); confirm argument-map.md is unchanged, in argument-nodes/C19.md
- [X] T016 Append Results (word count, fields present, untraced statements 0, provisional links used, edges confirmed vs flagged, strongest counterargument chosen, "counted N + merged pending M" per reason) under a "Results" heading in specs/rp-136-c19-argument/quickstart.md

## Dependencies

- RP-110..RP-113 → Phase 1 → Phase 2 → US1 → US2 → Polish. US2 needs only Phase 2 and could be drafted alongside US1,
  but T013 needs both.
- Within US1: T006-T010 are sequential edits of one draft; T011 needs T006-T010.

## Parallel example

- T002 and T003 read different files and run together.

## Implementation strategy

MVP: US1 (five traced fields). Then US2 (edges) and the node file. Stop at "implemented, awaiting the lead's
adversarial check"; the lead merges the node into argument-map.md.

## Phase 6: Convergence

- [X] T017 Record in trace.md that lead decision 3 (2026-12-03) replaces FR-013's "flagged for the lead" status with "proposed" for the C20 and C18 edges, and scopes the C09 edge to the audit trail of in-workspace changes, per FR-013 (contradicts)

## Phase 7: Convergence

- [X] T018 Adopt the RP-156 proposed claim wording, adapted, as lit/C19.json revised_claim (records and screens against a stated reference set make the deterministic process auditable and flag near-literal overlap with those references at an unmeasured error rate; they do not trace material imported through an LLM's training data; licence fields are unverified user assertions; not proof of originality, lawful use or quality), with a wording_log entry citing RP-156, per red team RP-156 claim_verdict and proposed_claim_wording (contradicts)
- [X] T019 Replace lit/C19.json counterargument with the RP-156 strongest counterargument (LLM-imported material invisible to provenance, unrecoverable by attribution, partly caught by similarity with unknown recall, undocumented by licence fields) and add a claim-level redteam_response with items CL-01.. (verdict, strongest counterargument, proposed wording, R3 concession), each with answer_type, per red team RP-156 (missing)
- [X] T020 Rewrite argument-nodes/C19.md (six fields, at most 275 words, target 250) from counted links only: narrowed claim, warrant with R1-R4 as narrowed or conceded (R3 conceded), qualifiers, the RP-156 strongest counterargument and the honest answer (conceded: C19 describes an auditable process record and a near-literal screen, not an overlap-risk assessment, until RQ19 measures screening error), red-team merges marked "(pending re-review)", per brief node rule and red team RP-156 (partial)
- [X] T021 Update specs/rp-136-c19-argument/trace.md with a dated RP-156 section tracing every changed node statement to counted links, red-team merges (pending re-review) or the red-team record, per FR-010 and SC-002 (partial)

## Phase 8: Convergence

- [X] T022 Restate lit/C19.json revised_claim with the review's proposed wording (library similarity screen against an approved reference set; a track's top line; reference and licence labels are user declarations checked only for form), update the counterargument (Morreale and Deng no longer cited as support) and the CL-02/CL-04 claim-level responses (no "reported with references, detector and threshold"; no shipped user path runs the screen), with a wording_log entry citing review-round3-C19, per review-round3-C19 claim_wording and node_review.counterargument (contradicts)
- [X] T023 Rewrite argument-nodes/C19.md (six fields, at most 275 words): R3 warrant "licence and provenance labels are user declarations checked only for form (conceded; audits find published licence metadata mostly missing or wrong: Longpre et al.)"; qualifiers "an independent symbolic test", library screen with no shipped GUI/CLI/MCP path comparing each track's top line; response without "reported with references, detector and threshold"; drop "(pending re-review)" for reviewed works; X1 offline path, fixed build and seed, one machine if words allow, per review-round3-C19 node_review (contradicts)
- [X] T024 Append a review-round3 section to specs/rp-136-c19-argument/trace.md tracing each changed node statement to counted links or the code (file:line), with counts R1 3/0, R2 2/2, R3 4/1, R4 6/4 (+Pichot once source recorded), per FR-010 and SC-002 (partial)

## Phase 9: Convergence

- [X] T025 Make the node word-neutral fixes: Warrant R1 cites Souza et al. instead of Miles et al.; Qualifiers "catching transposed but not re-rhythmed or inner-voice copies"; record X4 invalid class counting 56 exit-4 parameter refusals in lit/C19.json gaps (no words left in the node); append a review-round4 section to trace.md with counts R1 3/0, R2 2/2, R3 4/1, R4 7/4, per review-round4-C19 node_review (contradicts)

## Phase 10: Code alignment (paper-code-mismatches item(s) 8, 2026-12-03)

**Goal**: paper text for C19 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T026 Verify the code facts of paper-code-mismatches item(s) 8 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: include/midigenesis/workspace/store.h:35-41 (app version per workspace), src/export/package.cpp:409 (engineVersion per export), src/analysis/analysis.cpp:615-619, :622-640, include/midigenesis/analysis/analysis.h:84-86
- [X] T027 Correct `docs/lab/paper/evidence/literature/C19.json` to match the code, neutrally and without product promises: `revised_claim`, C19-R1 `revised_text` and `argument_note`, C19-R2 `argument_note`, `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T028 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C19.json` parses

## Phase 11: Convergence (review-round5-C19)

- [X] T029 Correct lit/C19.json gaps (screenOriginality analysis.cpp:622-642; append the reference-normalised 0.35 default threshold; restate the T019 sentence) and, optional issue 5, revised_claim "export bundle's reproducibility manifest and AI session audit", with wording_log entries, per review-round5-C19 issues 3-5 (partial)
- [X] T030 Apply the optional node qualifier (flags a track's top line sharing 35% of a reference's 6-grams, missing re-rhythmed, inner-voice or short copies) word-neutrally (offsets: "in-sample", "the screen"), keep the node at <= 275 words by the quickstart Step 2 command, and append a review-round5 section to trace.md, per review-round5-C19 node_review issue 6 (partial)
- [X] T031 Add claim-level review_response items with answer_type for review-round5-C19 (issues 4, 6, claims summary) and run python -I scripts/quality_gate.py scan (T10 clean) and the integrate.py count check (R1 3/0, R2 2/2, R3 4/1, R4 7/4), per review-round5-C19 claims (missing)

## Phase 12: Checklist-review node fixes (2026-12-03)

**Goal**: the node meets its own feature spec after the checklist pass. **Independent test**: the six fields are <= 275 words by the stated count and every changed statement traces to a counted link, register entry or experiments.md.

- [X] T032 Node docs/lab/paper/argument-nodes/C19.md: Experiments say no experiment measures screening error and that RQ19 is deferred (experiments.md §1 Blocked arms); six fields <= 275 words (whitespace tokens of the six bulleted fields with bold labels; heading, open items, Sources and Check excluded) — done: Experiments begin "no experiment measures screening error (RQ19 deferred)"; 272 words
- [X] T033 trace.md: row 17 matches the restored sentence; append a checklist-review section with the word count — done: row 17 updated and section C1-C2 appended
- [X] T034 Run `python -I scripts/quality_gate.py scan` (T10 clean) — done: quality_gate scan 0 wording hits

## Phase 13: Legacy review-response answer codes (redteam-register, 2026-12-03)

**Goal**: every review-response item of C19 carries an answer_type (a rebuttal, b narrower scope, c concession, d drop or replace) matching the action actually taken. **Independent test**: integrate.py run on a scratch copy of docs/lab/paper lists 0 C19 findings without an answer type and still counts 366 links.

- [X] T035 Add `answer_type` to the 49 legacy items of lit/C19.json `review_response` (46 reason-level, 3 claim-level) after checking each response and action against the current field text and wording_log; where a later review round replaced the action, add `superseded_by` {round, action}; change no other field (verdict, access, source_url, cache_sha256, directness); add one wording_log entry "answer_type coded for 49 legacy review items"; keep indent 1, key order and trailing newline — done: 49 coded (b 8, c 41), 5 superseded_by {round, action}; semantic diff shows only answer_type/superseded_by keys and one wording_log entry added
- [X] T036 Run tools/integrate.py on a scratch copy of docs/lab/paper (not in the repo): C19 shows 0 review items without an answer type and the counted-link total is unchanged (366); check `git diff --stat` adds lines only; run `python -I scripts/quality_gate.py scan` (T10 clean) — done: C19 review-response 60 items, no answer_type 0; counted 366; no unknown shapes; diff lines changed are only the trailing commas on the preceding `action` lines; quality_gate scan 0 wording hits

## Phase 14: Joining clause in the Warrant (RP-002 FR-002, 2026-12-03)

**Goal**: the Warrant says how the four reasons together reach the claim (RP-002 FR-002, "Checklist review 2026-12-03" clarification), with no new fact and no claim stronger than Claim (final). **Independent test**: the Warrant ends with one joining clause naming R1-R4; the six fields are <= 275 words by the RP-002 counting rule (whitespace tokens of the six bulleted fields with bold labels; heading, Open items and Check excluded).

- [X] T037 Node Warrant: add "Jointly: R1-R2 supply record and screen, R3-R4 their limits." from C19-R1..R4 revised_text; T023 R3 wording kept; trims: Qualifiers "top lines" (Claim keeps "a track's top line"), Response "awaits RQ19" (Experiments keeps the screening-error sentence), Experiments "support only R1's premise, not the screen"; lit/C19.json not edited; trace.md rows J1-J4; six fields 272 -> 275 words — done
- [X] T038 Run `python -I scripts/quality_gate.py scan` (T10 clean) and the RP-002 word count — done

## Phase 15: Joining-clause review (independent reviewer, 2026-12-03)

**Goal**: the Warrant's joining clause follows from the four reasons in lit/C19.json (revised_claim, revised_text, argument_note), adds no fact, is no stronger than Claim (final), says how the reasons together reach the claim (RP-002 FR-002) and reads as a plain sentence. **Independent test**: the clause below is in the node; six fields <= 275 by the RP-002 rule.

- [X] T039 Node Warrant joining clause: "Jointly: R1-R2 supply record and screen, R3-R4 their limits." -> "Jointly, R1-R2 supply record and screen, which R3-R4 limit." (plain sentence; 9 words; node 275) — done
- [X] T040 Run the RP-002 word count and `python -I scripts/quality_gate.py scan` — done
- [X] T041 Trace the new joining clause: trace.md row J5 — done

## Phase 16: Node Check line and edge status (RP-002 T057, T042; 2026-12-03)

- [X] T042 Node Check line (outside the word count): "Check: pending adversarial check (lead)" -> "Check: review-round5-C19 — pass; closed (adversarial-review.md, Round 2 (node checks))", from docs/lab/paper/adversarial-review.md "Round 2 (node checks)" — done
- [X] T043 Node Edges: "(C18, C20 proposed)" -> "(C18, C20 reciprocated)" (C18 now "relates to C19"; C20 "related to C19 (provenance)"); words unchanged (275) — done

## Phase 17: Convergence

- [X] T044 Add a trace.md edge row for the node Edges status "(C18, C20 reciprocated)" (was "proposed"; C18 Edges "relates to C19", C20 Edges "related to C19 (provenance)"), per contracts/c19-node.md items 3 and 6 (partial) — done: trace.md gained edge row E1: C18 and C20 edges reciprocated, quoting C18 'relates to C19' and C20 'related to C19 (provenance)'; supersedes rows 23, 24, R10, Q12

## Phase 18: Convergence

- [X] T045 Update the spec Clarification and data-model Check line ("pending adversarial check (lead)") to the recorded form the node carries (review-round5-C19, pass), with dated notes, per contracts/c19-node.md item 1 (contradicts) — done: spec Clarification and data-model updated with dated notes

## Phase 19: Convergence

- [X] T046 Replace quickstart step 2 (its one-liner counts the six bullet markers too and prints 281 > 275) with the RP-002 six-field one-liner (six field lines, bold labels included; heading, bullet markers and Check line excluded), with a dated note, per SC-003 (contradicts) — done: quickstart step 2 runs the RP-002 one-liner (prints '6 275') with a dated note
