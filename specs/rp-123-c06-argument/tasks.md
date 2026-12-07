# Tasks: Argument node C06 (RP-123)

**Input**: Design documents from `specs/rp-123-c06-argument/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-058..RP-061 are implemented (their reason texts and
notes are final in `docs/lab/paper/evidence/literature/C06.json`).

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-123-c06-argument`,
`SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup

- [X] T001 Confirm RP-058..RP-061 converge sections report "implemented, awaiting re-review" in `specs/rp-058-c06-r1-evidence/tasks.md` .. `specs/rp-061-c06-r4-evidence/tasks.md`; otherwise stop
- [X] T002 Create directory `docs/lab/paper/argument-nodes/` if missing (do not touch `docs/lab/paper/argument-map.md`)

## Phase 2: Foundational

- [X] T003 Extract from `docs/lab/paper/evidence/literature/C06.json` the final `revised_claim`, each reason's `revised_text` and `argument_note`, and which links are counted vs "awaiting re-review", into scratch `sk-c06/rp123-inputs.md`
- [X] T004 [P] Extract the C06 entry of `docs/lab/paper/counterarguments.md` and the X4 and X6 results and the blocked-arm list from `docs/lab/paper/experiments.md` into `sk-c06/rp123-inputs.md`

## Phase 3: User Story 1 - Complete C06 node (P1)

**Goal**: six-field block per `specs/rp-123-c06-argument/contracts/node.md`.
**Independent test**: quickstart steps 1-5.

- [X] T005 [US1] Write `docs/lab/paper/argument-nodes/C06.md` with heading `### C06 (RP-123) - Bounded critique and revision` and fields: Claim (final) per research D1 (aesthetics untested); Warrant per D2 ("C06, because R1 ...; R2 ...; R3 ...; R4 ... Together ..."); Qualifiers (code, reasoning and text evidence, no music study; oracle locations; verifier-plus-resampling caveat)
- [X] T006 [US1] Add Strongest counterargument (C06 register entry) with **Response:** partial concession per research D3 in `docs/lab/paper/argument-nodes/C06.md`
- [X] T007 [US1] Add Experiments per research D4 in `docs/lab/paper/argument-nodes/C06.md`: no X tests revision (LLM arms blocked); X4 80/80 refusals per class as substrate for R2/R4; X6 5/5 testable pitch metrics passed, 2 misassigned, accent alignment failed velocity invariance, as a limit for R4; no quality claims
- [X] T008 [US1] Mark any statement resting on merged links awaiting re-review "(pending re-review)" and ensure each also cites a counted link, in `docs/lab/paper/argument-nodes/C06.md`

## Phase 4: User Story 2 - Edges (P2)

**Independent test**: quickstart step 2 (Edges field) and contract item 3.

- [X] T009 [US2] Add Edges in `docs/lab/paper/argument-nodes/C06.md`: depends on C05 (executable tools supply specific feedback), depends on C09 (versioned state allows rollback of a damaging round), qualified by C13 (checks are diagnostics); each "proposed, for the lead's thesis step"; no circular support
- [X] T010 [US2] Add the line `- **Check:** pending adversarial check (lead)` in `docs/lab/paper/argument-nodes/C06.md`

## Phase 5: Polish

- [X] T011 Run quickstart checks in `specs/rp-123-c06-argument/quickstart.md` (fields 6, words <= 275, no quality claims, argument-map.md untouched) and do the sentence-by-sentence trace audit, recording the trace table in `sk-c06/rp123-trace.md`
- [X] T012 Trim to about 250 words if over, keeping all six fields, in `docs/lab/paper/argument-nodes/C06.md`

## Dependencies

Setup → Foundational → US1 → US2 → Polish. T003 and T004 can run in parallel (different sources).

## Implementation strategy

MVP = US1 (claim, warrant, qualifiers, counterargument, experiments); then edges; then audit and trim.

## Phase 6: Convergence

- [X] T013 Trim `docs/lab/paper/argument-nodes/C06.md` from 268 words toward about 250 at the lead's re-review (now under the 275 hard limit), and update the Qualifiers line once the pending music links (Ding 2026, Dai et al. 2026, MusiChat) are counted or rejected, per FR-006, FR-009 (partial)

## Phase 7: Convergence (round-3 review, `lit/review-round3-C06.json`)

- [X] T014 Replace the last sentence of C06 `revised_claim` in `docs/lab/paper/evidence/literature/C06.json` with the reviewer's "Its effect on aesthetic quality is untested: no controlled study exists, and the only expert ratings near this question (Dai et al. 2026 ...) are descriptive." and log it in `wording_log` per review claim_wording (contradicts)
- [X] T015 Warrant in `docs/lab/paper/argument-nodes/C06.md`: change "and only that" to "nothing beyond that is shown"; add Ding to R1 and R4 (narrow clause), "when the location is right" to R2 per review node_review (contradicts)
- [X] T016 Qualifiers: music evidence is Ding 2026 (single-author preprint, Strudel programs) counted for R1 and R4; Dai et al. 2026 and MusiChat partial; name Dai's descriptive 5-rater expert comparison of a symbolic repair step; "MINT, Snell et al." without pending text, per review node_review (partial)
- [X] T017 Counterargument: cite Saunders et al. Fig 7b and Valmeekam et al. (binary 74% vs detailed 86%) instead of Huang for "resampling keeps most gains"; Response: add Ding's +10.83 and +14.83 points for localized over generic feedback at equal budget, per review node_review (partial)
- [X] T018 Trim the node to about 250 words (shorten Experiments and Edges) and rerun the quickstart checks per FR-006, review node_review (partial)

## Phase 8: Convergence (red team RP-143, `lit/redteam-C06.json` claim level)

- [X] T019 Narrow C06 `revised_claim` in `docs/lab/paper/evidence/literature/C06.json` per the red team's proposed_claim_wording (sound deterministic check the reviser cannot see or edit; mostly within a few rounds; model-dependent; resampling a competitive baseline; nothing shown about musical quality, which adjacent studies suggest can stay flat or fall) with a wording_log entry per redteam claim_verdict/proposed_claim_wording (missing)
- [X] T020 Verify and record the aesthetic-clause evidence (Pan et al. 2407.04549, Huang et al. ICML 2024 2402.14285 Sec 6.5, Hidaka et al. 2608.30694) as a claim-level `aesthetic_clause_evidence` list with `merged_from` "redteam-RP-143", and replace "no controlled study exists" with "untested in-domain; adjacent studies point toward flat or lower quality" per redteam claim_level finding (missing)
- [X] T021 Rewrite C06 `counterargument` to the red team's strongest counterargument (Exact Feedback range 17-100%, local 39%; EvalPlus, Stroebl; Olausson, Hidaka; Pan) with the honest answer (conceded; narrowed claim) and add a claim-level `redteam_response` per redteam strongest_counterargument, FR-004 (missing)
- [X] T022 Rewrite `docs/lab/paper/argument-nodes/C06.md` (six fields, <= 275 words, target 250): final wording, warrant from the narrowed R1-R4, qualifiers, the red team's counterargument and answer, experiments, edges; mark merged items "(pending re-review)" and the check line per FR-001, FR-002, FR-009, ledger acceptance (partial)
- [X] T023 Run quickstart checks 1-6 and record the word count per FR-006, SC-001..SC-005 (partial)

## Phase 9: Convergence (round-4 review, `lit/review-round4-C06.json` claim level)

- [X] T024 Replace C06 `revised_claim` with the review's proposed_revised_claim ("often within a few rounds depending on constraint family and model"; controller-level mean final success 17.4-99.8% across 19 models, 39.3% local; one adjacent text study for the quality clause) and log it in `wording_log`, per review claim_wording (contradicts)
- [X] T025 Apply the review's counterargument_fix to C06 `counterargument` (controller-level means 17.4-99.8%; binary feedback gave most of the gain in two of three domains (Stechly et al.), Valmeekam dropped as a separate source) and add the partial literature answer (Ding located vs generic; Stechly Blocksworld 87% vs 72% resampling), per review claim_wording counterargument_fix and node_review (contradicts)
- [X] T026 Correct `aesthetic_clause_evidence`: Pan supports the clause (same-model judge; 23 essays); Huang 2402.14285 mixed (OA proxy fell as rule loss fell, but the 15-listener test favoured SCG on all four dimensions); Hidaka does not bear on the clause (no quality measure distinct from its target; kept as R1 contrary); update `gaps` to match, per review aesthetic_clause_review (contradicts)
- [X] T027 Correct the claim-level `redteam_response` (aesthetic bearing copied onto Huang and Hidaka; revised_claim wording) and add round-4 entries, per review redteam_response_review claim (partial)
- [X] T028 Rewrite `docs/lab/paper/argument-nodes/C06.md` from the review's proposed_node (<= 275 words): no pending tag on Ding; Adnan-Kuhn not in the warrant until re-review confirms its count; R2 re-check as a design property; R3 "code and reasoning"; quality qualifier cites Pan only; counterargument "model means 17-99.8%" with the partial literature answer; ImpossibleBench Sec 5.2 marked "(pending re-review)", per review node_review (contradicts)
- [X] T029 Log the DataCite identity lookup for Huang et al. (10.48550/arxiv.2402.14285) and the RP-123 round-4 decision in `search-log-C06.jsonl`, per review no_direct_search_review (missing)

## Phase 10: Code alignment (paper-code-mismatches item(s) 12, 2026-12-03)

**Goal**: paper text for C06 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T030 Verify the code facts of paper-code-mismatches item(s) 12 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/orchestration/revision_specialist.cpp:192-199 (seeded regeneration), src/analysis/localization.cpp:136-147 (self-median check), src/orchestration/independent_critic.cpp:56-61, :91 (constraints received, unused), full_song_workflow callers tests/real_validation only
- [X] T031 Correct `docs/lab/paper/evidence/literature/C06.json` to match the code, neutrally and without product promises: `gaps` (code-alignment sentence); add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T032 Correct `docs/lab/paper/argument-nodes/C06.md`: Experiments: shipped loop is test-tool only and reseeds against a self-median check (<= 275 words, whole file); shorten fields, never drop them
- [X] T033 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C06.json` parses

## Phase 11: Convergence (round-5 review, `lit/review-round5-C06.json` claim level)

- [X] T034 Apply the review's counterargument_fix to C06 `counterargument` ('binary feedback matched or beat detailed feedback, and resampling beat both, in three of four domains') and correct the claim-level round-4 response (wording_log), per review claim_wording and W5 (contradicts)
- [X] T035 Extend the C06 `gaps` code-alignment sentence: revision_specialist.cpp:192-214; locks, locality and guarded-metric regression check (:120-157, 175-189, 252-269); default studio session runs one critique-revision pass staged for approval (coordinator.cpp:39, 122-127, 641-657); only the multi-round loop is test-only; verified at origin/main ef73eb90 (wording_log), per review W8, fixes_needed 4 (partial)
- [X] T036 Replace `docs/lab/paper/argument-nodes/C06.md` with the review's proposed_node (one of four domains; ImpossibleBench 'near zero' without pending tag; reviser keeps other notes and guarded metrics; studios one pass, multi-round test-only) and confirm <= 275 words by the six-bullet whitespace count, per review W9 and node_review, FR-006 (contradicts)
- [X] T037 Add CL-01.. ids and `answer_type` to every claim-level `redteam_response` item and add round-5 items, per review W11, fixes_needed 5 (missing)
- [X] T038 Run `python -I scripts/quality_gate.py scan`, check `lit/C06.json` parses, every link keeps source_url/access full_text where it had them, and simulate integrate.py counts (R1 3/3, R2 6/5, R3 7/6, R4 5/4), per review fixes_needed 7 and SC checks (missing)

## Phase 12: Warrant joining clause (RP-002 FR-002, checklist review 2026-12-03)

- [X] T039 Add the FR-002 joining clause to the Warrant of docs/lab/paper/argument-nodes/C06.md (RP-002 T046): "Jointly: R1 repairs; R2, R4 guard checked constraints; R3 bounds rounds." (revised_claim; C06-R1..R4 revised_text) and bring the node from 278 (over) to 275 (RP-002 rule: six field lines, bold labels included; heading, bullet markers, Check excluded). FR-002 "claim, because ..." form kept. Trims, no qualifier, concession or reviewed number removed: "that" dropped in R1; "Ding 2026" -> "Ding" in the Warrant (year stays in Qualifiers); R2 "re-checks preserve accepted constraints, by design"; R3 "in many code, reasoning settings"; R4 "only those they specify"; Qualifiers "Evidence: code, reasoning, text"; Counterargument "gains depend on checker and reviser"; Response "located feedback beat generic" and "(Ding: +10.8, +14.8)" (unit "points" dropped; values unchanged). Edges unchanged
- [X] T040 Replace the whole-file word count in quickstart.md step 3 with the RP-002 rule (six field lines; one-line python -I check matching node_words.py)

## Phase 13: Convergence

- [X] T041 Align SC-003's counting rule ("heading and bold labels excluded, as the review files count") with the RP-002 rule now used by quickstart.md step 3 and the lead (bold labels included; heading, bullet markers and Check excluded), with a dated note; the node is 275 by the RP-002 rule per SC-003 (contradicts) — done: SC-003 now counts the six field lines by the RP-002 rule (bold labels included; heading, bullet markers and Check line excluded) with a dated note "Updated 2026-12-03 (RP-123 T041)" naming the old rule; node 275 by that rule

## Phase 14: Joining-clause review (independent reviewer, 2026-12-03)

- [X] T042 Review the T039 joining clause and trims against lit/C06.json, FR-002 and review-round3..6-C06 — done: clause rewritten as a sentence: "Jointly, R1 adds repairs, R2 and R4 guard checked constraints, and R3 bounds rounds."; restored the unit "points" in the Response "(Ding: +10.8, +14.8 points)" (lit/C06.json C06-R1 argument_note: 10.83 and 14.83 points, with absolute repair 16% and 19%, i.e. percentage points; review-round4/5-C06 proposed_node wording); "C06, because" opening kept; to stay at 275: R3 "gains often arrive early (R3: CRITIC, Self-Debug)" (the code-and-reasoning domain stays in Qualifiers "Evidence: code, reasoning, text"). Six fields 275 by the RP-002 rule

## Phase 15: Convergence

- [X] T043 Change contracts/node.md acceptance item 2 ("counted over the whole block") to the RP-002 rule that SC-003 now states (six field lines, bold labels included; heading, bullet markers and Check line excluded), with a dated note per SC-003 (contradicts) — done: contracts/node.md acceptance 2 now states the RP-002 rule of SC-003 with a dated note (node 275)
- [X] T044 Add the Check line the contract and data-model require (the node has none) in the recorded form (adversarial-review.md Round 2 (node checks): "review-round6-C06 — pass; closed (adversarial-review.md, Round 2 (node checks))", outside the word count) and update the contract/data-model Check row from "pending adversarial check (lead)" with a dated note, per contracts/node.md and rp-002 FR-007 (missing) — done: C06 node gained '- **Check:** review-round6-C06 — pass; closed (adversarial-review.md, Round 2 (node checks))' (outside the count, node 275); contract block and data-model Check row updated to the recorded form with dated notes
