# Tasks: Argument node C18 (RP-135)

**Input**: specs/rp-135-c18-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/node-c18.md, quickstart.md)
**Prerequisites**: RP-106..RP-109 implemented (Phase B order); lead's "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c18/node/

## Phase 1: Setup
- [ ] T001 Create the scratch subdir sk-c18/node/ (argument-nodes/ already exists with C01-C07)

## Phase 2: Foundational
- [ ] T002 Read the final lit/C18.json (revised_claim, R1-R4 revised_text and argument_note, counterargument, gaps) and list the C18 rows with counted=True in claim-evidence-matrix.csv into sk-c18/node/sources.txt
- [ ] T003 [P] Read counterarguments.md § C18, experiments.md (§1 blocked arms incl. RQ18; X6 table row melody.motif_recurrence) and preregistration.json (RQ18 "no album layer in product") and note what bears on C18 in sk-c18/node/sources.txt
- [ ] T004 [P] Read the revised claims in lit/C01.json, lit/C13.json, lit/C14.json, lit/C15.json and lit/C19.json and the P1 → P2 dependency in argument-map.md to confirm or drop each proposed edge (research.md D4)

## Phase 3: User Story 1 - Complete node for C18 (P1)
Goal: six-field block per contracts/node-c18.md, about 250 words or fewer, every statement traced.
Independent test: quickstart.md steps 1-3.
- [ ] T005 [US1] Write "Claim (final)" in argument-nodes/C18.md: 1-2 sentences distilled from revised_claim ("encode and check" measurable cross-track constraints; perceived coherence not claimed; arcs user-set) (research.md D1)
- [ ] T006 [US1] Write "Warrant" in "C18, because R1 ...; R2 ...; R3 ...; R4 ... Together ..." form from the final reason texts, naming only counted links
- [ ] T007 [US1] Write "Qualifiers": palette evidence audio-only and partly production imprint; order evidence from audio features and playlists with disagreeing arcs; duplication evidence corpus-to-output; the product has no album layer; revision-3 merges await re-review
- [ ] T008 [US1] Write "Strongest counterargument" = production/performer identity plus small order effects (Kim et al.; Neto et al. 2025 random-control result) with the concession and narrowing (research.md D2); a pending link (e.g. Vall et al.) may be named once as "pending re-review"
- [ ] T009 [US1] Write "Experiments": no X1-X7 run includes an album-level plan; RQ18 blocked (no album layer); X6 found melody.motif_recurrence invariant to tempo, velocity and transposition and lower after a pitch shuffle in 24/24 pieces, within single pieces only (research.md D3); no provider observations
- [ ] T010 [US1] Write the "Check: pending (lead), see adversarial-review.md round 2" line

## Phase 4: User Story 2 - Edges fit the combined thesis (P1)
Independent test: quickstart.md step 4.
- [ ] T011 [US2] Write "Edges" in argument-nodes/C18.md from T004: depends on C01, depends on C15, depends on C19, qualified by C13, and C14 only if its revised claim supports a consistency-vs-diversity trade-off; each with a one-clause justification; record dropped edges and why in specs/rp-135-c18-argument/trace.md

## Phase 5: Polish
- [ ] T012 Build the trace table (sentence → matrix row | counterarguments.md entry | X result | claim text) in specs/rp-135-c18-argument/trace.md; remove or reword any untraced sentence in argument-nodes/C18.md
- [ ] T013 Run quickstart.md steps 1-6 (six fields, <= ~250 words with heading and Check line excluded, traces, no perceived-coherence claim, edges, write scope) and fix failures in argument-nodes/C18.md only
- [ ] T014 Report to the lead: node path, word count, edges kept or dropped, and that argument-map.md, adversarial-review.md, lit/C18.json, the ledger and the manuscript were not edited

## Dependencies
T001 → T002, T003, T004 (parallel) → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014.

## Parallel example
T003 (register and experiments) and T004 (other claims' texts) read different files and can run together.

## Implementation strategy
MVP = the six-field node (US1 + US2 together, as the node is one block); then trace audit.
