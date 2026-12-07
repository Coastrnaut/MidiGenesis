# Tasks: Argument node C14 (RP-131)

**Input**: Design documents from `specs/rp-131-c14-argument/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/node.md, quickstart.md
**Tests**: none requested; validation by quickstart.md checks.
**Order**: runs after RP-090..RP-093 implement (Phase B, after the lead's "proceed").

## Phase 1: Setup

- [X] T001 Confirm `docs/lab/paper/argument-nodes/` exists and `docs/lab/paper/argument-nodes/C14.md` does not; the new file is the only one touched in that folder

## Phase 2: Foundational

- [X] T002 Collect the node's sources: final C14-R1..R4 links and argument notes from `docs/lab/paper/evidence/literature/C14.json` (counted per `docs/lab/paper/claim-evidence-matrix.csv`; revision-3 merges noted as unreviewed), the C14 entry of `docs/lab/paper/counterarguments.md`, X7 from `docs/lab/paper/experiments.md`, pillar P5 and dependency lines from `docs/lab/paper/argument-map.md`, and the format of `docs/lab/paper/argument-nodes/C03.md`

## Phase 3: User Story 1 - Reader sees why C14 holds, how narrowly, and what X7 found (P1)

**Goal**: six-field node <= 275 words. **Independent test**: quickstart steps 1, 2 and 4.

- [X] T003 [US1] Write `## C14` and **Final wording.** in `docs/lab/paper/argument-nodes/C14.md`: conditional (few, genuinely conflicting objectives; versus one fixed weighted-sum score; retention of trade-offs only, not better music) and a clause that the paper's own X7 did not meet the condition
- [X] T004 [US1] Write **Warrant.**: R1 objectives can conflict (Freitas and Guimaraes, Jaques et al.; MetaCompose and Wu et al. unreviewed if merged) → R2 a nondominated set keeps alternatives one weighted sum cannot reach (Akhter et al.; Chen and Li unreviewed if merged) → R3 per-region elites keep them distinct (MAP-Elites/QD, overlapping authors) → R4 unknown values must be handled explicitly or dominance is distorted
- [X] T005 [US1] Write **Qualifiers.**: few objectives (Allmendinger et al.); weighted sum only (Chebyshev and epsilon-constraint reach non-convex points); R2-R4 evidence outside music; R3 at most two independent sources plus any merged independent links; merged links unreviewed
- [X] T006 [US1] Write **Counterargument.**: `counterarguments.md` C14 (tuned or lexicographic or Chebyshev scores may suffice; many objectives make nearly all candidates nondominated; diversity needs valid similarity measures); concede many-objective degeneration, weight sweeps (Xin et al., Golovin and Zhang, unreviewed if merged) and X7; rebut on scope (one fixed weighted sum, which X7's composite was)
- [X] T007 [US1] Write **Experiments.**: X7 only (RQ14): pools of 10 on 5 objectives, median 8 of 10 nondominated (range 5-10), 0.68 of ND candidates outside the composite's top 3 versus 0.70 for a random ranking (P = 0.15), near-zero correlations (median |rho| <= 0.22) read as neither conflict nor agreement, the high nondominated share expected with 5 objectives on a pool of 10, composite weights never varied; does not show that Pareto retention helps or finds better music; X7 did not test R3 or R4

## Phase 4: User Story 2 - Edges fit the thesis (P2)

**Goal**: edges named by claim ID. **Independent test**: quickstart step 3.

- [X] T008 [US2] Write **Edges.** in `docs/lab/paper/argument-nodes/C14.md`: depends on C13 (objectives are diagnostic metrics, not quality); qualifies the selection step of C06 (bounded revision); consumes C05 outputs (tool metrics); P5 with C19 only if supported; confirm or correct each against `docs/lab/paper/argument-map.md`

## Phase 5: Polish

- [X] T009 Run quickstart.md steps 1-4 and the checks in `specs/rp-131-c14-argument/contracts/node.md` (<= 275 words, six fields in order, every cited work, in links or contrary, counted or marked unreviewed (SC-002 covers links and contrary entries); no overclaim, leaving room for the RP-151 red team, quotes < 15 words); shorten fields, never drop them
- [X] T010 Confirm no other file changed (`argument-map.md`, `counterarguments.md`, `lit/C14.json`, manuscript untouched); record "node written, awaiting the lead's adversarial check"

## Dependencies

RP-090..RP-093 final polish task → T001-T002 → US1 (T003-T007, same file, sequential) → US2 (T008) → T009-T010.

## Parallel example

None inside the node (single file); T002's source reads can be done in any order.

## Implementation strategy

MVP = US1 (the node's argument with the honest X7 field). US2 adds the edges for the lead's merge.

## Phase 6: Convergence

- [X] T011 Replace the last sentence of `revised_claim` in `docs/lab/paper/evidence/literature/C14.json` with claim_wording.proposed_revised_claim_last_sentence (nearly unrelated, median |rho| <= 0.22; strongest pair chord-tone vs groove weakly negative, median rho -0.22; 0.68 vs 0.70 bears on discrimination only, no inference of conflict) and log it in `wording_log`; documented default: the ledger acceptance of RP-131 (findings answered "in the node and in lit/C14.json") supersedes FR-001's no-edit rule for claim-level fields in this reconciliation, per review-round3-C14.json claim_wording (contradicts)
- [X] T012 Replace `gaps` with claim_wording.gaps_proposed (MetaCompose read and partial; drop "conflict only weakly" and "shows what a single score discards"; add the C14-R4 Shadbahr sentence), logged in `wording_log` per review-round3-C14.json (contradicts)
- [X] T013 Warrant of `docs/lab/paper/argument-nodes/C14.md`: cite counted links only (the review's proposed Warrant; drop MetaCompose, Wu, Chen and Li, Kulesza and Taskar, Neumann; Emmerich and Deutz without "unreviewed"; add Bussemaker et al.) per FR-004/SC-002 and review node_review (contradicts)
- [X] T014 Qualifiers: replace "R2-R4 evidence is outside music" with the review's text (music evidence is Jaques et al. and Freitas and Guimaraes; weighted-sum, R3 and R4 evidence outside music) per FR-004 (contradicts)
- [X] T015 Experiments: replace "near-zero correlations ... neither conflict nor agreement" with "nearly unrelated objectives (median |rho| <= 0.22; chord-tone vs groove weakly negative, median rho -0.22)" per FR-007/SC-003 (contradicts)
- [X] T016 Counterargument: drop "(unreviewed)" after Xin et al. and Golovin and Zhang; keep the strongest counterargument (weight sweep or Chebyshev family) with the scope rebuttal; mark the red-team field "(pending RP-151)" per FR-006 (partial)
- [X] T017 Edges: "Depends on C13 (objectives are diagnostics); qualifies how C06's resampled or revised candidates are selected; in P5 with C10-C13 and C19." (drop the unjustified C05 edge; documented deviation from SC-004's expected C05) per FR-008 (contradicts)
- [X] T018 Check the node: six fields, <= 275 words (target 250), every cited work counted or a contrary/counterargument entry, quotes < 15 words per SC-001/SC-002 (partial)

## Phase 7: Convergence

- [X] T019 Narrow `revised_claim` in `docs/lab/paper/evidence/literature/C14.json` per RP-151 claim_verdict narrow: add pool size to the condition (pool large enough to populate the front), concede weight sweeps/Chebyshev and the two multi-task replications (Xin; Kurin), keep the X7 sentence; log in `wording_log` per ledger acceptance (RP-151 findings answered) (contradicts)
- [X] T020 Replace the claim-level `counterargument` with the red team's strongest counterargument and the honest answer (conceded for MidiGenesis's regime; claim narrowed to few conflicting objectives with large pools), and add a claim-level `redteam_response` (claim_verdict, strongest_counterargument, evidence_not_verified, screened_out_in_full_text) (missing)
- [X] T021 Update `gaps` with the untested items the red team raised (unknown-value frequency per pool; similarity-measure validity; per-pair conflict measurement) (partial)
- [X] T022 Rewrite `docs/lab/paper/argument-nodes/C14.md`: final wording with pool size; Warrant from counted links only incl. Hu (R2) and Nordmoen (R3) marked pending re-review; Qualifiers (per-pair conflict; large pools; similarity measure unvalidated; R4 conditional); Counterargument states the RP-151 strongest counterargument and the honest answer; Experiments X7; Edges; <= 275 words per FR-002..FR-008 (contradicts)
- [X] T023 Check the node: six fields, <= 275 words, every cited work counted, contrary or pending, quotes < 15 words per SC-001/SC-002 (partial)

## Phase 8: Convergence

- [X] T024 Replace the middle sentence of `revised_claim` with the review's proposed_revised_claim_middle_sentence (Chebyshev or randomized scalarization reaches every Pareto point, a weight sweep the supported ones; in training a single scalarization matched Pareto-seeking optimizers; with pools of ten nothing shown retained that a few weightings or a Chebyshev score would not); log in `wording_log` per review-round4-C14.json claim_wording (partial)
- [X] T025 Update `gaps`: state that the widened C14 directness rule was adopted post hoc after evidence collection, report the music-rule count beside it (C14 rule R1 1, R2 2, R3 1, R4 0 direct counted; music rule R1 1, R2 1, R3 0, R4 0), and fix the Shadbahr clause (minimal effect even at 25-50% missing) per review-round4-C14.json directness_rule_review (missing)
- [X] T026 Qualify Xin et al. and Kurin et al. "in training" (each arm returns one model judged by averaged metrics) in the claim-level `counterargument` and fix any claim-level redteam_response wording that says they show a single score matches Pareto retention, per review-round4-C14.json redteam_answers_review (partial)
- [X] T027 Replace `docs/lab/paper/argument-nodes/C14.md` with the review's proposed_node_275_words (no pending markers, Nordmoen out of the Warrant, unsupported-including-balanced points, Shadbahr at 25-50% for classifier accuracy, explicit R2 concession, Xin/Kurin "in training"); verify Shadbahr attribution against the link; <= 275 words per FR-002..FR-008 (contradicts)
- [X] T028 Run the counting check over every C14 link (revision >= 3 needs source_url or cache_source_url, cache_sha256 and access full_text) and validate C14.json parses per SC-001 (partial)

## Phase 9: Convergence

- [X] T029 Replace `docs/lab/paper/argument-nodes/C14.md` with review-round5-C14.json node_review.proposed_node_275_words (Nordmoen et al. added to the R3 Warrant now that it counts); verify <= 275 words and that every cited work is counted, contrary or counterargument per FR-002..FR-008 (partial)
- [X] T030 Re-run the counting check (revision >= 3 links: source_url or cache_source_url, cache_sha256, access full_text), the T10 scan and validate C14.json parses per SC-001 (partial)

## Phase 10: Code alignment (paper-code-mismatches item(s) 6, 2026-12-03)

**Goal**: paper text for C14 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T031 Verify the code facts of paper-code-mismatches item(s) 6 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/analysis/ranking.cpp:133-140 (score first, crowding ties), src/mcp/evolution_tools.cpp:1147-1150 (population <= 16, evaluations <= 64)
- [X] T032 Correct `docs/lab/paper/evidence/literature/C14.json` to match the code, neutrally and without product promises: `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T033 Correct `docs/lab/paper/argument-nodes/C14.md`: Final wording: neither X7 nor the score-first, 64-evaluation search meets the condition (<= 275 words, whole file; quickstart numbers kept); shorten fields, never drop them
- [X] T034 Correct the shared paper text that states the same thing: manuscript.md §3.7 ranking sentence
- [X] T035 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C14.json` parses

## Phase 11: Convergence

- [X] T036 Replace the node Final wording in `docs/lab/paper/argument-nodes/C14.md` by review-round6-C14.json node_final_wording_proposed (score-first is a method property, not part of the condition; 64-evaluation cap qualified); node <= 275 words (wc -w) per FR-003/FR-005 (contradicts)
- [X] T037 Append revised_claim_sentence_proposed to `C14.revised_claim` so claim and node agree; wording_log with previous text per FR-004 and review-round6-C14.json claim_wording (partial)
- [X] T038 Replace the code-alignment sentence in `C14.gaps` by gaps_code_sentence_proposed (schema caps 1139-1141, enforced 409-413, truncation 458-466, ranking archive 142-157, discovery-lab near-duplicate filter, research-only diversity search, unknown treatment), every file:line re-checked at origin/main ef73eb90; wording_log per FR-004 (partial)
- [X] T039 Add a `wording_log` entry recording that commit b58910aa also changed the node Final wording, with its previous text, per review-round6-C14.json worker_field_fixes (partial)
- [X] T040 Qualify `closest_work` "explicit unknowns" (explicit in dominance; front score known-only) and record a claim-level `review_response` answering every round-6 finding with answer_type per review-round6-C14.json unlisted_code_fact_R4 (partial)
- [X] T041 Report replacement text for manuscript.md §3.7 (ranking also keeps a diversity archive) to the lead without editing manuscript.md; run `python -I scripts/quality_gate.py scan` and check C14.json parses and all links keep source_url/full_text (partial)

## Phase 12: Joining clause in the Warrant (RP-002 FR-002, 2026-12-03)

**Goal**: the Warrant says how the four reasons together reach the claim (RP-002 FR-002, "Checklist review 2026-12-03" clarification), with no new fact and no claim stronger than Claim (final). **Independent test**: the Warrant ends with one joining clause naming R1-R4; the six fields are <= 275 words by the RP-002 counting rule (whitespace tokens of the six bulleted fields with bold labels; heading, Open items and Check excluded).

- [X] T042 Node Warrant: add "Jointly, R1 sets the conflict condition; R2-R4 keep distinct, rankable trade-offs." from C14-R1..R4 revised_text and the conditional revised_claim; word-neutral trims: two-author citations hyphenated (Freitas-Guimaraes twice, Emmerich-Deutz, Le Digabel-Wild, Jakob-Blume), no citation, qualifier, concession or number removed; six fields 274 -> 275 words — done
- [X] T043 spec.md clarification and contracts/node.md item 1: heading `## C14` -> `### C14 (RP-131) - <short title>` with a dated note (RP-002 T049); FR-003's whole-file `wc -w` rule left for the lead (RP-002 T049 counting-rule part) — done
- [X] T044 Run `python -I scripts/quality_gate.py scan` (T10 clean) and the RP-002 word count — done

## Phase 13: Convergence

- [X] T050 Replace FR-003's whole-file `wc -w` count by the RP-002 counting rule (six field lines with bold labels; heading, bullet markers, notes and Check excluded; the node is 275 by that rule, 291 by whole-file `wc -w`), with a dated note, per FR-003 and RP-002 T049 (contradicts) — done: FR-003 amended with a dated note (RP-002 rule, hard limit 275); checklist CHK011 note updated; node 275 by the RP-002 rule

## Phase 14: Convergence

- [X] T051 Replace quickstart step 1 (whole-file count 291 and the old `Final wording.`-style labels, which report all six fields missing) with the RP-002 six-field one-liner FR-003 names since T050, with a dated note, per FR-003 and SC-001 (contradicts) — done: quickstart step 1 runs the RP-002 one-liner (prints '6 275') with a dated note
- [X] T052 Add the Check line to the C14 node (it has none) in the recorded form "- **Check:** review-round6-C14 — revise, applied; closed (adversarial-review.md, Round 2 (node checks))", outside the word count, per rp-002 FR-007 (missing) — open: the C14 node edit was not in this pass's node touch-ups (lead decision) — done: node Check line in the recorded form (lead, 2026-12-03)
