# Tasks: Argument node C16 (RP-133)

**Input**: specs/rp-133-c16-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c16-node.md, quickstart.md)
**Prerequisites**: RP-098..RP-101 implemented ("implemented, awaiting re-review") and the lead's "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Every shell command sets `SPECIFY_FEATURE_DIRECTORY=specs/rp-133-c16-argument SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup
- [X] T001 Confirm RP-098..RP-101 status and collect per-reason "counted N + merged pending M" from their reports

## Phase 2: Foundational
- [X] T002 [P] Read the C16 rows of claim-evidence-matrix.csv (counted=True only) and the revised claim and argument notes in lit/C16.json
- [X] T003 [P] Read the C16 entry of counterarguments.md, X1 and X3 (and X2, X4-X7 headings) in experiments.md, and the C01, C03, C13, C15, C18, C19 revised claims in lit/C##.json plus argument-nodes/C01.md edges

## Phase 3: User Story 1 - A reader sees why C16 holds and how far (P1)
Goal: node with final wording, warrant, qualifiers and experiments.
Independent test: quickstart.md steps 2-6.
- [X] T004 [US1] Write argument-nodes/C16.md heading and **Claim (final)** per research.md R1 (no stronger than the revised claim; no quality claim)
- [X] T005 [US1] Write **Warrant** ("C16, because ..." R1-R4) and **Qualifiers** (learned models; R2 alignment audio-only; style-relative ranges; cited listening results concern their systems) in argument-nodes/C16.md
- [X] T006 [US1] Write **Experiments**: X3 density (ρ 0.88-0.89 sampled; post hoc 0.97-0.98, truncation deviation noted) and energy limit (ρ ≥ 0.8 in 0 of 6 for velocity); X1 for the counterargument only; X2 (C01/C02), X4 (C07), X5 (C08), X6 (C13), X7 (C14) not bearing

## Phase 4: User Story 2 - Counterargument answered or conceded (P1)
Independent test: quickstart.md step 4 (trace) and contract item 5.
- [X] T007 [US2] Write **Strongest counterargument** (register entry) and **Response**: concede adherence ≠ quality and partly-by-construction adherence (X1); rebut measurability with counted learned-generator evidence (FIGARO ablation, Pop Music Transformer beat STD); answer over-regularisation via R4 ranges; if re-review has counted Senn/Datseris by then, fold the listening concession in

## Phase 5: User Story 3 - Edges explicit and non-circular (P2)
Independent test: quickstart.md step 7.
- [X] T008 [US3] Write **Edges** per research.md R5 (depends on C01; supports C03 if its text relies on followed parameters; qualified by C13; C15/C18 siblings; C19 none), each with relation, justification and status (confirmed/revised/dropped/new)

## Phase 6: Polish
- [X] T009 Add **Open items** (pending merged items per reason; proposed C16-R2 rewording if RP-099 recorded one) and `**Check:** pending (lead adversarial check).` to argument-nodes/C16.md
- [X] T010 Count words of the six field bodies (<= 250, hard 275) and trim if needed
- [X] T011 Fill the trace table in specs/rp-133-c16-argument/research.md (every factual statement → matrix row, register entry or X result); 0 untraced
- [X] T012 Run quickstart.md steps 1-8; confirm argument-map.md untouched; status "node delivered, awaiting lead adversarial check"

## Dependencies
T001 → T002/T003 (parallel) → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012. MVP: US1 + US2.

## Phase 7: Convergence
- [X] T013 Give the C15/C18 sibling edges and the C19 no-edge a one-line justification in docs/lab/paper/argument-nodes/C16.md, keeping the six field bodies <= 250 words (hard 275) per FR-007 (partial)
