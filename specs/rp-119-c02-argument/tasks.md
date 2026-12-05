# Tasks: Argument node C02 (RP-119)

**Input**: specs/rp-119-c02-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c02-node.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/`. Scratch work goes in `sk-c02/`.

**Tests**: none requested. **Gate**: Phases 2+ start only after "proceed" and after RP-042..RP-045 are implemented
(FR-008). No git writes; argument-map.md is not edited.

## Phase 1: Setup

- [X] T001 Collect the counted C02 links per reason (work_key, directness, verdict) into sk-c02/node-sources.csv from claim-evidence-matrix.csv
- [X] T002 [P] Collect the C02 entries (line numbers and short labels) into sk-c02/node-sources.csv from counterarguments.md
- [X] T003 [P] Collect the X1, X2 and X6 results bearing on C02 (exact numbers) and note that no X compares hierarchical with flat generation, in sk-c02/node-sources.csv from experiments.md

## Phase 2: Foundational

- [X] T004 Read the post-RP-042..045 state of lit/C02.json (revised claim, the four argument notes, the merged links marked provisional) and update sk-c02/node-sources.csv with the merged-but-unreviewed links flagged "provisional"
- [X] T005 Create the directory argument-nodes/ (new) for argument-nodes/C02.md

## Phase 3: User Story 1 - complete, traceable node (P1)

Goal: `## C02` with six bold-labelled fields totalling 275 words or fewer, plus a sources note.

Independent test: quickstart.md steps 1-3.

- [X] T006 [US1] Write **Final wording** (one sentence of about 40 words or fewer, from the revised claim; association, explicit structure, gains not universal) in argument-nodes/C02.md
- [X] T007 [US1] Write the **Warrant** as "C02, because" R1 (whole-song upper layer), R2 (given motifs with named operations), R3 (explicit boundary positions) and R4 (external validator catches plan errors), jointly covering form, material, boundaries and plan correctness, in argument-nodes/C02.md
- [X] T008 [US1] Write the **Qualifiers**:
  - association, not causation;
  - trained models only;
  - most hierarchies copied from real songs (Compose & Embellish the exception);
  - the strongest cascade has a lead-sheet upper layer;
  - R4 evidence is non-music.

  Edit argument-nodes/C02.md.
- [X] T009 [US1] Write the **Counterargument** "structure can be learned implicitly" (Museformer; Yin et al. parity over 30 s; ChatMusician repeat signs; Jazz Transformer and Museformer-extension nulls), rebutted by the explicit-control scope (named, checkable targets; 30 s limit; Museformer's prior is itself a fixed assumption), with the label-only nulls conceded, in argument-nodes/C02.md
- [X] T010 [US1] Write the **Experiments** field:
  - X6: motif_recurrence fell 24 of 24 and phrase_development fell 19 of 24 under shuffle (construct checks for R2's
    "measurable");
  - X1: 60 of 60 identical MGL compiles (a stable plan target);
  - X2: structured 24 of 24 vs prose 6 of 24 preset (post hoc; ceiling on scored attributes; LLM plans not shown);
  - no X compares hierarchical with flat generation, and none is quality or listening evidence.

  Edit argument-nodes/C02.md.
- [X] T011 [US1] Write the **Edges**, each with a relation, a justification and "to confirm":
  - depends on C01: the typed plan is where the hierarchy lives and is checked;
  - supports C17: section-level plans;
  - supports C15: explicit motifs and harmonic context;
  - relates to C03: procedural engines realise the plan layers;
  - qualified by C13: structure metrics are diagnostics.

  Edit argument-nodes/C02.md.
- [X] T012 [US1] Add the **Sources** note (excluded from the word count) listing the matrix rows, the counterarguments.md C02 entries and the experiments.md sections used, in argument-nodes/C02.md

## Phase 4: User Story 2 - edges consistent with the thesis (P2)

Independent test: contract item 6.

- [X] T013 [US2] Compare the edges with argument-map.md's pillars and provisional dependencies (P1 → P2; C01 enables C15-C18). Flag any edge that conflicts, or that would be circular as justification, for the lead in sk-c02/node-edges-check.txt, and adjust argument-nodes/C02.md

## Phase 5: Polish

- [X] T014 Trace every factual sentence of argument-nodes/C02.md to a source row in sk-c02/node-trace.csv. Remove or mark "(provisional)" any sentence without a counted source, and make sure no provisional link is the sole support
- [X] T015 Run the quickstart.md word count and field check (6 fields, 275 words or fewer), compare the X numbers with experiments.md, and append the results under "Results" in specs/rp-119-c02-argument/quickstart.md
- [X] T016 Confirm `git status --short docs/lab/paper/argument-map.md docs/lab/paper/manuscript.md` shows no change from this feature, for docs/lab/paper/argument-map.md

## Dependencies

- RP-042..RP-045 implemented → Setup → Foundational → US1 (T006-T012 in order, one file) → US2 → Polish.
- T002 and T003 run in parallel with T001.

## Implementation strategy

MVP is US1 (complete node). US2 checks the edges. The lead runs the adversarial check and merges the node into
argument-map.md.

## Implementation notes (2026-12-03, Phase B)

- argument-nodes/ already existed (other claims' nodes); C02.md created there.
- The heading follows the peer nodes (`### C02 (RP-119) - ...`, with the field "Claim (final)") instead of the planned `## C02`, so the lead can merge the nodes uniformly.
- The six fields total exactly 275 words (sources and open items excluded).
- Provisional merged links are listed only under "Open items", never as support.
- T013: the C02 -> C01 "depends on" edge conflicts with C01's node ("C02 sibling, no edge"); flagged for the lead (scratch node-edges-check.txt). No circular justification.
- T016: argument-map.md and manuscript.md unchanged by this feature.
- Reviewer checklist checklists/argument.md left open (lead decision).

## Phase 6: Convergence

- [X] T017 Lead: settle the C02 -> C01 edge. The C02 node says "depends on C01" but the C01 node says "C02 sibling, no edge"; align one of the two nodes when merging into argument-map.md, per contract item 6 (partial)
- [X] T018 Lead: accept the peer-node heading `### C02 (RP-119) - ...` (used by C01, C04-C06) or switch to the contract's `## C02` when merging, in argument-nodes/C02.md per contract item 1 (contradicts) — done: peer-node heading accepted; spec.md Clarifications and FR-011 now name `### C02 (RP-119) - <short title>` (checklist pass, 2026-12-03); node unchanged
- [X] T019 Lead: run the adversarial check on argument-nodes/C02.md and, after the RP-042..045 re-review, move any confirmed merged link from "Open items" into the Qualifiers or Experiments text if it changes them, per FR on provisional links (partial) — done: adversarial node checks in lit/review-round3-C02.json, review-round4-C02.json and review-round5-C02.json node_review, applied in d3959b49, 28238a08, 158451d2; no confirmed merged link is left in Open items; ledger RP-119 done 3e01eeb3. The node's closing Check line still says 'lead adversarial check pending' (stale; node file outside this tidy-up)

Status: implemented, awaiting the lead's re-review and adversarial check.

## Phase 7: Convergence

- [X] T020 Replace the revised claim's tail "evidence for automatic plan checking comes from non-music planning" with the reviewer's wording ("mostly from non-music planning; one music preprint (StruSpec) shows verifier feedback improves repair of LLM-written music programs, without a self-critique comparison") in lit/C02.json revised_claim per review-round3-C02 claim_wording (contradicts)
- [X] T021 Replace the two false qualifiers in argument-nodes/C02.md ("R1 has no counted direct study" -> "R1's one direct study uses a lead sheet, not a form plan"; "R4's counted evidence is outside music" -> "R4's one music study has no self-critique arm"), keeping the six fields at 275 words or fewer, per review-round3-C02 node_review (contradicts)
- [X] T022 Mark X2 as post hoc in the Experiments field of argument-nodes/C02.md per node_review experiments_use (partial)
- [X] T023 Use "relates to" for both the C01 and the C03 edges in argument-nodes/C02.md per node_review edge_C01_C02 and the C03 asymmetry (contradicts)
- [X] T024 Refresh the Open items in argument-nodes/C02.md to the round-3 outcome (C&E counted direct; CAST, similarity preprint and Sears 2017 partial; van Kranenburg, Sears 2014, the three Kambhampati-group studies and StruSpec counted; Collins and DJustify accepted as contrary; directness relabelled under the music-claim rule) per node_review (partial)

## Phase 8: Convergence

- [X] T025 Answer the claim verdict "narrow": adapt redteam-C02.json proposed_claim_wording into lit/C02.json revised_claim and log it in wording_log, per redteam-C02.json (RP-139) claim_verdict (contradicts)
- [X] T026 Record a claim-level redteam_response in lit/C02.json answering claim_verdict and strongest_counterargument with a/b/c/d (missing)
- [X] T027 Answer the strongest counterargument head-on in argument-nodes/C02.md (no LLM-written form plans tested; structure metrics unvalidated; X6 true by construction) per strongest_counterargument (contradicts)
- [X] T028 Update the node's Claim, Warrant and Qualifiers to the reconciled wording and answer the four must_answer items, keeping the six fields at 275 words or fewer, per reasons[].must_answer (missing)
- [X] T029 Record the red-team responses in the node (outside the six fields) and refresh Open items and Check, per lead rule "RP-119 cannot close until every finding is answered" (missing)

## Phase 9: Convergence

- [X] T030 Apply the three revised_claim edits (lead sheet, structure graph or given form; upper layers learned from real songs or written by the authors, MELONS and C&E generate their own; newer models' structured self-checks) and add a wording_log entry correcting the RP-139 Wang copied-form statement, per review-round4-C02 claim_wording (contradicts)
- [X] T031 Update claim-level redteam_response C-F2 (no "copied structures") and C-F5 (node now says X6 is a metric check), per redteam_response_review (partial)
- [X] T032 Apply node fixes: Claim "lead sheet, structure graph or given form"; R3 warrant "long notes and a closing tonic"; R4 warrant scoped to GPT-4-era studies and acceptance with retries, SIMMER in the counterargument; "LLMs sometimes copy given motifs"; "R1's one 15-listener whole-song study"; "X6 (metric check, not C02 evidence)"; confirm or drop C15/C17 edges; six fields at 275 words or fewer, per node_review (contradicts)
- [X] T033 Refresh node Red-team answers, Open items and quickstart Results for round 4 (missing)

## Phase 10: Convergence

- [X] T034 Replace the node R3 warrant with 'real boundaries carry long notes and a closing tonic; an explicit timeline made boundaries audible (R3);' keeping the six fields at 275 words or fewer, per review-round5-C02 W3 (contradicts)
- [X] T035 Reword the node red-team R4 line to 'feedback won in Game of 24, detailed feedback in Blocksworld' and refresh Open items (round 5 applied; edge pairs left to the lead), per review-round5-C02 node_review (partial)
- [X] T036 Record a claim-level round-5 review_response and wording_log entry in lit/C02.json; update quickstart Results (missing)

Note (round 5): results recorded in research.md (the round-5 brief limits writes to tasks.md, research.md and trace.md, so quickstart.md was left unchanged).

## Phase 11: Convergence

- [X] T037 Lead: update the stale closing Check line of `docs/lab/paper/argument-nodes/C02.md` ("lead adversarial check pending") to record the completed node checks (review-round3..5-C02.json node_review; T019) per FR on node status (partial) — done: C02.md Check line now names lit/review-round5-C02.json (highest round; node_review applied as W1-W12) as the completed lead check, red team RP-139 answered

## Phase 12: Checklist-review node fixes (2026-12-03)

**Goal**: the node meets its own feature spec after the checklist pass. **Independent test**: the six fields are <= 275 words by the stated count and every changed statement traces to a counted link, register entry or experiments.md.

- [X] T038 Add one warrant sentence saying why R1-R4 jointly entail the claim (R1 the association; R2-R4 control: countable, locatable, enforced targets) to docs/lab/paper/argument-nodes/C02.md, trimming elsewhere; six fields <= 275 words (whitespace tokens of the six bulleted fields with bold labels; heading, open items, Sources and Check excluded), per checklist review FR-003 — done: warrant ends "Jointly, R1 gives the association; R2-R4 give control, making targets countable, locatable and enforced"; 263 words
- [X] T039 Check that every C02 node statement follows from counted links, counterarguments.md, redteam-C02.json or experiments.md (X6 24/24 and 19/24; X1 60/60; X2 24/24 vs 6/24), per checklist review SC-002 — done: X6 24/24 and 19/24, X1 60/60, X2 24/24 vs 6/24 match experiments.md; claim and counterargument trace to lit/C02.json and redteam-C02.json
- [X] T040 Run `python -I scripts/quality_gate.py scan` (T10 clean) and record the word count — done: quality_gate scan 0 wording hits; six fields 263 words
- [X] T041 Drop the C02 "relates to C01" edge (C01 dropped it as non-inferential; edges reconciliation) and refresh the Open items note; update docs/lab/paper/argument-map.md (C02 status row, "Not reciprocated" table, label-fixes note, C01-C18, C10-C04..C06, C10-C09, C14-C20 rows) to match the nodes after this phase (C10, C17, C18, C19, C20 edges) — done: C02 Edges start "supports C17"; argument-map.md not-reciprocated table now lists C10-C09 and C20-C01, label-fixes note says none left, C02 status row updated

## Phase 13: Convergence

- [X] T042 Align the word-count rule in contracts/c02-node.md item 2 and data-model.md Constraints (`wc -w` of the field lines, which counts the six bullet markers: 269) with the RP-002 rule (six field lines, bold labels included; heading, bullet markers, notes and Check excluded: 263; hard limit 275) with a dated note, per contracts/c02-node.md item 2 (partial) — done: contracts/c02-node.md item 2 and data-model.md Constraints now state the RP-002 rule (bullet markers, notes, Check excluded; 263, hard limit 275) with dated notes recording the old wc -w count (269)

## Phase 14: Convergence

- [X] T043 Replace the quickstart step 1 word count (field lines between heading and **Sources**, bullet markers included: 274 printed vs 263 by the RP-002 rule) with the RP-002 six-field count, per contracts/c02-node.md item 2 (contradicts) — done: quickstart step 1 keeps the label check and adds the RP-002 one-liner (prints '6 263') with a dated note
