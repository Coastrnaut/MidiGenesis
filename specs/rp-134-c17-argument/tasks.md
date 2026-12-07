# Tasks: Argument node C17 (RP-134)

**Input**: Design documents from `specs/rp-134-c17-argument/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" and after RP-102..RP-105 are implemented (their final reason
texts and argument notes are in `docs/lab/paper/evidence/literature/C17.json`).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-134-c17-argument`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c17/`.

## Phase 1: Setup

- [X] T001 Confirm `docs/lab/paper/argument-nodes/C17.md` does not exist yet and that RP-102..RP-105 tasks.md converge sections say "implemented, awaiting re-review"; stop and report otherwise
- [X] T002 Create `specs/rp-134-c17-argument/trace.md` with header `| node statement | source | counted / pending re-review |`

## Phase 2: Foundational

- [X] T003 Extract into `sk-c17/rp134-inputs.md`: the C17 `revised_claim` and the four final reason texts and argument notes from `docs/lab/paper/evidence/literature/C17.json`; counted links per reason from `docs/lab/paper/claim-evidence-matrix.csv` and merged-pending items (revision 3, `review_status` "awaiting re-review"); the C17 entry of `docs/lab/paper/counterarguments.md`; X1, X2, X3, X6 results from `docs/lab/paper/experiments.md`; pillar P1 and dependencies from `docs/lab/paper/argument-map.md`; the format of `docs/lab/paper/argument-nodes/C01.md`

## Phase 3: User Story 1 - Complete C17 node (P1)

**Goal**: six-field node, about 250 words (hard limit 275), every statement traced.
**Independent test**: quickstart steps 1-6.

- [X] T004 [US1] Write `docs/lab/paper/argument-nodes/C17.md` heading `### C17 (RP-134) - Section plans and full-song structure` and the **Claim (final)** field per research D1, adjusted to the final reason texts
- [X] T005 [US1] Write the **Warrant** ("C17, because ...", R1 need, R2 target, R3 and R4 checkable fields) and **Qualifiers** (research D3, circularity included) fields in `docs/lab/paper/argument-nodes/C17.md`
- [X] T006 [US1] Write the **Strongest counterargument** field (emergence by architecture or scale; Response: concession plus scoped rebuttal; NotaGen marked "(pending re-review)") in `docs/lab/paper/argument-nodes/C17.md`
- [X] T007 [US1] Write the **Experiments** field per research D5 (none tests the claim; X2, X3, X6, X1 with their numbers as neighbouring results; X4, X5, X7 do not bear) in `docs/lab/paper/argument-nodes/C17.md`
- [X] T008 [US1] Add one row per factual statement to `specs/rp-134-c17-argument/trace.md` (source: work_key + locator, counterarguments.md C17, or experiments.md Xn; status counted or pending re-review); reword any statement that rests only on a pending link

## Phase 4: User Story 2 - Edges consistent with the combined thesis (P2)

**Goal**: edges name target, relation and justification; shared sources disclosed.
**Independent test**: contract item 7.

- [X] T009 [US2] Write the **Edges** field per research D6 (C01 depends on; C02 sibling with shared Dai 2022, Museformer, Yin et al.; C03 depends on with MorpheuS shared; C13 qualified by; C18 supports; C16 related), each labelled "proposed" for the lead's thesis step, in `docs/lab/paper/argument-nodes/C17.md`; trace rows in `trace.md`

## Phase 5: Polish

- [X] T010 Add the **Open items** block (merged links not relied on alone, Dai 2021 C01/C17 key, stale RP-104/RP-105 ledger baselines) and `**Check:** pending (lead adversarial check).` outside the six fields in `docs/lab/paper/argument-nodes/C17.md`
- [X] T011 Count words of the six fields (labels included; heading, Open items and Check excluded); trim to about 250 (hard limit 275); run the quickstart in `specs/rp-134-c17-argument/quickstart.md`
- [X] T012 Record status "implemented, awaiting lead adversarial check" and the open reviewer checklist `checklists/argument.md` in the converge section of `specs/rp-134-c17-argument/tasks.md`

## Dependencies

- RP-102..RP-105 → Phase 1 → Phase 2 → US1 → US2 → Polish. All edits are to one file, so tasks run sequentially.

## Parallel example

- T008 (trace rows) may be filled while T009 is drafted only after T004-T007 are stable; otherwise sequential.

## Implementation strategy

MVP = US1 (six fields with trace). Then edges, then the word-count trim. Do not edit `argument-map.md`.

## Phase 6: Convergence

- [X] T013 Record the closing status in this file: "implemented, awaiting lead adversarial check", six-field word count (270, hard limit 275), the deferred LLM full-song candidates for RP-154, and the open reviewer checklist per FR-006, FR-009 and SC-003 (missing)

## Status (2026-12-03)

- Implemented, awaiting lead adversarial check (and blind red team RP-154). Node:
  `docs/lab/paper/argument-nodes/C17.md`; six fields 270 words (labels included; heading, Open items and Check
  excluded), under the 275 limit but above the 250 target. `argument-map.md` not edited.
- Claim narrowed to checkable full-song targets; brief adherence for LLM-authored section plans stated as untested.
  The architecture-or-scale counterargument is conceded for trained models and rebutted only in scope.
- Statements resting on merged links are marked pending; every statement is traced in `trace.md`. T003 inputs were
  gathered directly from the sources (no separate scratch file kept).
- Reviewer checklist `checklists/argument.md` left open.

## Phase 7: Convergence

- [X] T014 Narrow the node Claim to recurrence (the only target with counted evidence that local generation under-produces it) plus checkable boundary and tension targets; drop "section order" (no counted link); align `lit/C17.json` `revised_claim` with the node claim (wording_log entry), per FR-003, FR-006 and review-round3-C17.json node_review issue 1 and claim_wording (contradicts)
- [X] T015 Rewrite Qualifiers: remove "R1 has no counted direct link" and all "(pending)" markers; "Pati et al.'s two-sided inpainting not preferred" (Chang and Tan rated above baselines); name Van Balen 2013, Kaneshiro, Agres, Dahale and MusIAC as not counted, per FR-009 and node_review issue 2 (contradicts)
- [X] T016 Rewrite the Counterargument: NotaGen 41.7% vs 50.0% (no test, coherence not scored separately, classical); Museformer's coarse/fine attention to selected earlier bars as an engineered structural prior (partial concession); label the general-purpose LLM rebuttal as argued, per FR-004 and node_review issue 3 (contradicts)
- [X] T017 Fix Experiments: X2 duration unscored for the structured arm only (prose arm duration scored within +/-10% in 72/72), per FR-005 and node_review issue 4 (partial)
- [X] T018 Justify each edge by its logical relation (C02 hierarchical/typed plans; C03 engines realise section targets) and list shared works as a dependence caveat, per FR-010, SC-005 and node_review issue 5 (partial)
- [X] T019 Update Open items (counts after review, TOMI/M6(GPT)3 to RP-154, Dai 2021 bibliography doi:10.5281/zenodo.5625667, stale ledger baselines RP-104/RP-105 and RP-105 title), Check line, keep six fields <= 275 words, trace rows and status, per SC-002, SC-003 and node_review issue 6 (partial)

## Status round 3 (2026-12-03)

- review-round3-C17.json node_review applied: Claim narrowed to recurrence plus checkable boundary and tonal-tension
  targets ("section order" dropped) and `lit/C17.json` revised_claim aligned; pending markers removed; NotaGen vote
  shares; Museformer structural prior conceded; LLM rebuttal labelled argued; X2 duration wording fixed; edges
  justified by relation, shared sources as dependence caveat. Six fields 269 words (limit 275, above the 250 target).
- Awaiting blind red team RP-154 (lit/redteam-C17.json not yet read). Reviewer checklist left open.

## Phase 8: Convergence

- [X] T020 Adopt the red team's claim wording adapted to the narrowed claim in `lit/C17.json` revised_claim (wording_log), update claim-level `counterargument`, `gaps` and `closest_work` (TOMI), and record a claim-level `redteam_response` answering claim_verdict and strongest_counterargument, per redteam-C17.json (contradicts)
- [X] T021 Rewrite argument-nodes/C17.md: Claim per the narrowed claim; counterargument = TOMI plan-shaped circularity plus Museformer, with the honest answer (conceded, narrowed); qualifiers per the four narrowed reasons; new merges marked "(pending re-review)"; <= 275 words; trace rows and status, per FR-001..FR-010 and redteam-C17.json (contradicts)

## Status red team RP-154 (2026-12-03)

- Every finding of lit/redteam-C17.json for this feature answered in `redteam_response`; red-team merges verified
  (identity, sha256, locator read) and marked awaiting re-review. Reviewer checklist left open.

## Phase 9: Convergence

- [X] T022 Rewrite `lit/C17.json` revised_claim per review-round4 claim_wording: restore "per-section length and tonal tension", fix the grammar ("can also supply it without a plan"), TOMI clause "every arm was given the same section sequence, so the plan's own effect was not tested, and the gain needed the LLM plus reuse links", and account for M6(GPT)3 (LLM-authored plan, no unplanned arm); wording_log entry (contradicts)
- [X] T023 Update claim-level `counterargument`, `closest_work` (TOMI; add M6(GPT)3), `gaps` (M6 and Guo-Herremans read) and the claim-level `redteam_response` (M6 item now read; CL ids and `answer_type` codes), per review-round4-C17.json claims and redteam_answers (partial)
- [X] T024 Rewrite argument-nodes/C17.md: claim per T022; counterargument "every arm had the same given section sequence; LLM without reuse links at or below random (0.16=0.16, 0.10<0.22, 0.09<0.48); gain needed LLM plus reuse links"; drop "(pending re-review)" for reviewed TOMI/Suri, mark M6(GPT)3 and Guo-Herremans 2025 pending; Suri "humans also agreed poorly"; R2 "upper bound a design caution"; open items updated; <= 275 words, per review-round4-C17.json node_review and FR-001..FR-010 (contradicts)

## Status review round 4 (2026-12-03)

- review-round4-C17.json applied: revised_claim restores per-section length, grammar fixed, TOMI clause corrected,
  M6(GPT)3 named; counterargument, closest_work, gaps and claim-level redteam_response (CL-01..CL-04 with answer codes)
  updated; node rewritten (268 words in the six fields), new round-4 merges marked pending re-review.

## Phase 10: Convergence

- [X] T025 Replace the revised_claim M6 clause with the reviewer's wording "M6(GPT)3 realises an LLM-authored plan but has no plan ablation: its brief-match test compares it only with the dataset songs the descriptions came from, and its quality test uses curated outputs", per review-round5-C17.json claim_wording m6_clause (contradicts)
- [X] T026 Counterargument "has no unplanned arm" -> "has no plan ablation"; closest_work M6(GPT)3: drop "(pending re-review)", add "CIs overlap", "no plan ablation"; gaps: mark "TOMI gave both LLM arms the plan" corrected in round 4 and fix the round-4 M6 sentence and "both await re-review"; CL-04 response: "no plan ablation", drop "awaiting re-review", per review-round5-C17.json claim_wording counterargument_field and stale_text (contradicts)
- [X] T027 Node argument-nodes/C17.md: "has no plan ablation" without the pending marker; open items "reviewed in review-round5-C17 (partial / mixed)"; counts cite review-round5; keep <= 275 words in the six fields; wording_log entry, per review-round5-C17.json node_review (partial)

## Phase 11: Code alignment (paper-code-mismatches item(s) 11, 14, 2026-12-03)

**Goal**: paper text for C17 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T028 Verify the code facts of paper-code-mismatches item(s) 11, 14 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/analysis/analysis.cpp:562, :569-571 and src/analysis/structure_adherence.cpp:76 (no src/ caller), src/orchestration/llm_song_plan.cpp:414-421 (plan TEMPO/METER replace the brief's), src/mgl/compiler.cpp:693 (TENSION lossy), MG-637 CADENCE no-effect warning
- [X] T029 Correct `docs/lab/paper/evidence/literature/C17.json` to match the code, neutrally and without product promises: C17-R4 `argument_note`, `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T030 Correct `docs/lab/paper/argument-nodes/C17.md`: Qualifiers: no engine realises TENSION (six fields <= 275); shorten fields, never drop them
- [X] T031 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C17.json` parses

## Phase 12: Convergence

- [X] T032 Add a row to `trace.md` for the code-alignment C17 node change: Qualifiers clause (no engine realises our TENSION), sourced to lit/C17.json C17-R4 argument_note and gaps (src/mgl/compiler.cpp:693), so every node sentence stays traced per quickstart trace audit (partial)

## Phase 13: Convergence

- [X] T033 Replace the C17.gaps code-alignment last clause "TENSION is realised by no engine (compiler.cpp:693)" with the review wording (compose-request projection reports it lossy; the direct compile only stores it, src/mgl/arrangement.cpp:332), per review-round6-C17.json fixes_needed 3 and wording_proposals gaps (contradicts)
- [X] T034 Node argument-nodes/C17.md: Open items counts cite review-round6-C17.json; Check line "review rounds 3, 4, 5 and 6 applied"; six fields stay <= 275 words, per review-round6-C17.json node_review and fixes_needed 5 (partial)
- [X] T035 Record the claim-level review-round6 findings (gaps scope, MG-637 status, node references, redteam_needed false) in a claim-level `review_response` with answer_type and add wording_log entries with previous wording for every changed field, per review-round6-C17.json fixes_needed 5 (partial)
- [X] T036 Update trace.md: the node's R4 qualifier source now cites the compose-request projection scope (src/mgl/compiler.cpp:693, src/mgl/arrangement.cpp:332), per quickstart trace audit (partial)
- [X] T037 Check: `python -I scripts/quality_gate.py scan` clean (T10), lit/C17.json parses, every reason link has source_url and access full_text, simulated counts R1 4/4, R2 2/1, R3 7/5, R4 3/3, per review-round6-C17.json totals (partial)

## Phase 14: Checklist-review node fixes (2026-12-03)

**Goal**: the node meets its own feature spec after the checklist pass. **Independent test**: the six fields are <= 275 words by the stated count and every changed statement traces to a counted link, register entry or experiments.md.

- [X] T038 Node docs/lab/paper/argument-nodes/C17.md: give each edge a short justification (C01 plan layer; C03 engines realise sections, MorpheuS shared; C02 R1, R3 with shared Dai 2022, Museformer, Yin et al.; C15 motif recurrence; C13 diagnostics; C18 album plans; C16 energy, X3), per SC-005 and FR-010; six fields <= 275 words (whitespace tokens of the six bulleted fields with bold labels; heading, open items, Sources and Check excluded) — done: Edges name a justification for every target; shared Dai 2022, Museformer, Yin et al. (C02) and MorpheuS (C03) disclosed; 270 words
- [X] T039 Node C17.md: Experiments cover X1 (repeatable realisation only) and say X4, X5, X7 do not bear, per the spec clarification; record edge reciprocity in Open items — done: Experiments add "X1 (72/72, 60/60): repeatable realisation only. X4, X5, X7 do not bear."; reciprocity line in Open items (C13, C16 proposed)
- [X] T040 Append a checklist-review section to trace.md checking every row against the current counterargument, experiments and edges; run `python -I scripts/quality_gate.py scan` (T10 clean) — done: trace.md "Checklist-review node fixes" section; quality_gate scan 0 wording hits

## Phase 15: Joining clause in the Warrant (RP-002 FR-002, 2026-12-03)

**Goal**: the Warrant says how the four reasons together reach the claim (RP-002 FR-002, "Checklist review 2026-12-03" clarification), with no new fact and no claim stronger than Claim (final). **Independent test**: the Warrant ends with one joining clause naming R1-R4; the six fields are <= 275 words by the RP-002 counting rule (whitespace tokens of the six bulleted fields with bold labels; heading, Open items and Check excluded).

- [X] T041 Node Warrant: add "Jointly, R2-R4 give R1's plan checkable targets." from C17-R1..R4 revised_text; trim: R4 "separable fields" (Qualifiers keep "R4 score-level") — done
- [X] T042 Node Edges label "Edges" (was "Edges (proposed)") and Open items reciprocity note updated: C13 qualifies C17 and C16 relates to C17, so all edges are reciprocated (RP-002 T054/T055); trace.md section; six fields 270 -> 275 words — done
- [X] T043 Run `python -I scripts/quality_gate.py scan` (T10 clean) and the RP-002 word count — done

## Phase 16: Convergence

- [X] T044 Update the data-model Check row ("pending (lead adversarial check)") to the recorded state in adversarial-review.md Round 2 (node checks) (review-round6-C17, pass), with a dated note, per contracts/node.md and rp-002 FR-007 (contradicts) — done: data-model Check row gives the recorded state with a dated note
- [X] T045 Restyle the C17 node Check line ("review rounds 3, 4, 5 and 6 applied; red team RP-154 answered ...") to the recorded form "- **Check:** review-round6-C17 — pass; closed (adversarial-review.md, Round 2 (node checks))" (red-team detail can stay in Open items), outside the word count, per rp-002 FR-007 (partial) — open: the C17 node edit was not in this pass's node touch-ups (lead decision) — done: node Check line in the recorded form (lead, 2026-12-03)
