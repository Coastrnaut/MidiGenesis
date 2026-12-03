# Tasks: Argument nodes and combined thesis (RP-WP2)

**Input**: specs/rp-002-argument-nodes/ (spec.md, plan.md, research.md, data-model.md, contracts/argument-node.md)
**Ledger mapping**: RP-118..RP-137 = C01..C20. A node task is checked only when its RP ID is `done` in
`docs/lab/paper/ledger.json`. Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Each node task: precondition = the claim's four WP1 tasks closed (RP-(38+4(c-1))..+3); write the block per
contracts/argument-node.md (six fields, <= ~250 words, every sentence traced, no music-quality claim).

## Phase 1: Setup
- [X] T001 Combined-thesis skeleton with pillars P1-P5, provisional dependencies and 20 pending node rows in argument-map.md (commit 168771da)
- [ ] T002 Add the node block template (contracts/argument-node.md) and a `## Round 2 adversarial checks` section header to argument-map.md and adversarial-review.md

## Phase 2: Foundational
- [ ] T003 Build a per-claim source pack index (matrix rows, counterargument entry, WP1 argument notes, bearing X results) in specs/rp-002-argument-nodes/source-packs.md

## Phase 3: User Story 1 - One argument node per claim (P1)
Goal: 20 complete nodes. Independent test: a closed claim's block has all six fields and passes the trace audit.
Order: pillar roots C01, C07, C13 first; then the rest as their evidence closes. Drafting may run in parallel in
scratch files; writes to argument-map.md are serialized (no [P]). Candidate experiments are provisional: confirm
against experiments.md.

- [ ] T004 [US1] C01 node (RP-118): "Structured planning and deterministic compilation can improve constraint adherence"; candidate experiments X1, X2; block in argument-map.md
- [ ] T005 [US1] C07 node (RP-124): "Revision-aware edit contracts can preserve accepted state under conflicting proposals"; candidate experiments X4; block in argument-map.md
- [ ] T006 [US1] C13 node (RP-130): "Symbolic metrics are diagnostics, not universal quality measures"; candidate experiments X6; block in argument-map.md
- [ ] T007 [US1] C02 node (RP-119): "Hierarchical plans can improve explicit long-form structural control"; candidate experiments X2; block in argument-map.md
- [ ] T008 [US1] C03 node (RP-120): "Procedural generators complement general-purpose LLMs without model training"; candidate experiments X2, X3; block in argument-map.md
- [ ] T009 [US1] C04 node (RP-121): "Specialized agents may improve multitrack coordination under matched budgets"; candidate experiments none expected; confirm; block in argument-map.md
- [ ] T010 [US1] C05 node (RP-122): "Executable musical tools can reduce unsupported revision diagnoses"; candidate experiments none expected; confirm; block in argument-map.md
- [ ] T011 [US1] C06 node (RP-123): "Bounded critique and revision can improve specified constraints, not necessarily aesthetics"; candidate experiments none expected; confirm; block in argument-map.md
- [ ] T012 [US1] C08 node (RP-125): "Editable symbolic outputs support roundtrip and cross-tool inspection"; candidate experiments X5; block in argument-map.md
- [ ] T013 [US1] C09 node (RP-126): "Versioned persistence can improve recoverability and provenance"; candidate experiments X4; block in argument-map.md
- [ ] T014 [US1] C10 node (RP-127): "Explicit offline/remote boundaries can reduce unnecessary disclosure"; candidate experiments none expected; confirm; block in argument-map.md
- [ ] T015 [US1] C11 node (RP-128): "A provider-neutral layer enables scoped local-vs-remote comparison"; candidate experiments none expected; confirm; block in argument-map.md
- [ ] T016 [US1] C12 node (RP-129): "Budget reservation and bounded calls improve operational predictability"; candidate experiments none expected; confirm; block in argument-map.md
- [ ] T017 [US1] C14 node (RP-131): "Pareto search retains distinct trade-offs better than an unqualified single score"; candidate experiments X7; block in argument-map.md
- [ ] T018 [US1] C15 node (RP-132): "Explicit harmonic context and motifs can improve defined melody-structure measures"; candidate experiments X6; block in argument-map.md
- [ ] T019 [US1] C16 node (RP-133): "Explicit rhythmic and expressive parameters improve control of measurable attributes"; candidate experiments X3, X6; block in argument-map.md
- [ ] T020 [US1] C17 node (RP-134): "Section-level plans can improve measurable full-song brief adherence"; candidate experiments X2; block in argument-map.md
- [ ] T021 [US1] C18 node (RP-135): "A shared album plan can coordinate cross-track constraints while retaining diversity"; candidate experiments none expected; confirm; block in argument-map.md
- [ ] T022 [US1] C19 node (RP-136): "Provenance and similarity screening support auditable overlap-risk assessment"; candidate experiments X5; block in argument-map.md
- [ ] T023 [US1] C20 node (RP-137): "An openly documented hybrid platform can serve as a reproducible research instrument"; candidate experiments X1, X5; block in argument-map.md

## Phase 4: User Story 3 - Adversarial check and manuscript alignment (P1)
Goal: every node checked and the manuscript aligned. Independent test: per claim, a round-2 record with no open
objection and manuscript sentences no stronger than the node.

- [ ] T024 [US3] Independent adversarial check per node by a fresh reviewer given only the node, matrix and counterarguments; one record each (objections, resolution, verdict pass/revise/concede) in adversarial-review.md round 2 (RP-118..RP-137)
- [ ] T025 [US3] Revise nodes with verdict revise/concede and re-check in argument-map.md
- [ ] T026 [US3] Align manuscript sentences for each checked claim to its node (lead only, cite node) in manuscript.md

## Phase 5: User Story 2 - Combined thesis final (P1)
Goal: confirmed thesis and dependency structure. Independent test: every edge appears in both endpoint nodes; no
music-quality claim.

- [ ] T027 [US2] Confirm, revise or drop each provisional dependency (P1→P2, P1+P4→reproducibility, P3 needs P4, P3 needs P5, P5 qualifies) with reasons in argument-map.md
- [ ] T028 [US2] Edge-symmetry and circularity check across the 20 nodes in argument-map.md
- [ ] T029 [US2] Final combined-thesis wording plus abstract/introduction alignment in argument-map.md and manuscript.md

## Phase 6: Closure

- [ ] T030 Trace audit of at least 5 nodes (SC-002) recorded in specs/rp-002-argument-nodes/status.md
- [ ] T031 Close RP-118..RP-137 in ledger.json with evidence paths and set the status table rows to closed in argument-map.md

## Dependencies
WP1 (specs/rp-001-evidence-round2) per claim → node task → adversarial check → manuscript alignment. Thesis tasks
after all 20 nodes are checked. Nodes for different claims are parallel only in drafting; argument-map.md edits are
serialized by the lead.

## Parallel example
Draft C01, C07 and C13 nodes in parallel in scratch files, then the lead merges them into argument-map.md.

## Strategy
MVP = C01 node end to end (draft, check, manuscript) as the pattern; then pillar roots; then the rest.

## Phase 7: Convergence
- [ ] T032 Correct the "Known weak points" counts in argument-map.md (states 37 thin and 29 no-direct reasons; ledger baselines give 36 and 35) from the reconciled WP1 figures per FR-003 (contradicts)
- [ ] T033 Have a reviewer other than the spec author evaluate specs/rp-002-argument-nodes/checklists/argumentation.md (CHK001-CHK018) and fold failing items into spec.md per FR-007 (missing)

## Phase 8: Round 5 gate status refresh (2026-12-03, origin/main a3408665)
- [X] T034 Verify MG-612..643 states in `.autonomy/ledger.json` at origin/main a3408665 (28 of 32 pass; MG-629/630 pass; MG-638, MG-639, MG-642, MG-643 not) and replace every "not yet gated" statement about MG-629/630 in manuscript.md (sec. 3.9, capability table, RQ18 row), experiments.md, handoff.md and novelty-matrix.md with "pass at the batch gate on main a3408665, 2026-12-03", keeping "not evaluated"
- [X] T035 Add a dated update note (no rewrite of history) to baseline.md after the RQ18 update and append a dated note to deviations.md item 17; confirm argument-map.md has no stale gate-status statement
- [X] T036 Run `python -I scripts/quality_gate.py scan` (clean) and grep the paper files for "not yet gated", "merged, not gated" and "4 of 32" (0 hits outside dated historical notes)
