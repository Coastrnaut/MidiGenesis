# Tasks: Argument node C02 (RP-119)

**Input**: specs/rp-119-c02-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c02-node.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/`. Scratch work goes in `sk-c02/`.

**Tests**: none requested. **Gate**: Phases 2+ start only after "proceed" and after RP-042..RP-045 are implemented
(FR-008). No git writes; argument-map.md is not edited.

## Phase 1: Setup

- [ ] T001 Collect the counted C02 links per reason (work_key, directness, verdict) into sk-c02/node-sources.csv from claim-evidence-matrix.csv
- [ ] T002 [P] Collect the C02 entries (line numbers and short labels) into sk-c02/node-sources.csv from counterarguments.md
- [ ] T003 [P] Collect the X1, X2 and X6 results bearing on C02 (exact numbers) and note that no X compares hierarchical with flat generation, in sk-c02/node-sources.csv from experiments.md

## Phase 2: Foundational

- [ ] T004 Read the post-RP-042..045 state of lit/C02.json (revised claim, the four argument notes, the merged links marked provisional) and update sk-c02/node-sources.csv with the merged-but-unreviewed links flagged "provisional"
- [ ] T005 Create the directory argument-nodes/ (new) for argument-nodes/C02.md

## Phase 3: User Story 1 - complete, traceable node (P1)

Goal: `## C02` with six bold-labelled fields totalling 275 words or fewer, plus a sources note.

Independent test: quickstart.md steps 1-3.

- [ ] T006 [US1] Write **Final wording** (one sentence of about 40 words or fewer, from the revised claim; association, explicit structure, gains not universal) in argument-nodes/C02.md
- [ ] T007 [US1] Write the **Warrant** as "C02, because" R1 (whole-song upper layer), R2 (given motifs with named operations), R3 (explicit boundary positions) and R4 (external validator catches plan errors), jointly covering form, material, boundaries and plan correctness, in argument-nodes/C02.md
- [ ] T008 [US1] Write the **Qualifiers**:
  - association, not causation;
  - trained models only;
  - most hierarchies copied from real songs (Compose & Embellish the exception);
  - the strongest cascade has a lead-sheet upper layer;
  - R4 evidence is non-music.

  Edit argument-nodes/C02.md.
- [ ] T009 [US1] Write the **Counterargument** "structure can be learned implicitly" (Museformer; Yin et al. parity over 30 s; ChatMusician repeat signs; Jazz Transformer and Museformer-extension nulls), rebutted by the explicit-control scope (named, checkable targets; 30 s limit; Museformer's prior is itself a fixed assumption), with the label-only nulls conceded, in argument-nodes/C02.md
- [ ] T010 [US1] Write the **Experiments** field:
  - X6: motif_recurrence fell 24 of 24 and phrase_development fell 19 of 24 under shuffle (construct checks for R2's
    "measurable");
  - X1: 60 of 60 identical MGL compiles (a stable plan target);
  - X2: structured 24 of 24 vs prose 6 of 24 preset (post hoc; ceiling on scored attributes; LLM plans not shown);
  - no X compares hierarchical with flat generation, and none is quality or listening evidence.

  Edit argument-nodes/C02.md.
- [ ] T011 [US1] Write the **Edges**, each with a relation, a justification and "to confirm":
  - depends on C01: the typed plan is where the hierarchy lives and is checked;
  - supports C17: section-level plans;
  - supports C15: explicit motifs and harmonic context;
  - relates to C03: procedural engines realise the plan layers;
  - qualified by C13: structure metrics are diagnostics.

  Edit argument-nodes/C02.md.
- [ ] T012 [US1] Add the **Sources** note (excluded from the word count) listing the matrix rows, the counterarguments.md C02 entries and the experiments.md sections used, in argument-nodes/C02.md

## Phase 4: User Story 2 - edges consistent with the thesis (P2)

Independent test: contract item 6.

- [ ] T013 [US2] Compare the edges with argument-map.md's pillars and provisional dependencies (P1 → P2; C01 enables C15-C18). Flag any edge that conflicts, or that would be circular as justification, for the lead in sk-c02/node-edges-check.txt, and adjust argument-nodes/C02.md

## Phase 5: Polish

- [ ] T014 Trace every factual sentence of argument-nodes/C02.md to a source row in sk-c02/node-trace.csv. Remove or mark "(provisional)" any sentence without a counted source, and make sure no provisional link is the sole support
- [ ] T015 Run the quickstart.md word count and field check (6 fields, 275 words or fewer), compare the X numbers with experiments.md, and append the results under "Results" in specs/rp-119-c02-argument/quickstart.md
- [ ] T016 Confirm `git status --short docs/lab/paper/argument-map.md docs/lab/paper/manuscript.md` shows no change from this feature, for docs/lab/paper/argument-map.md

## Dependencies

- RP-042..RP-045 implemented → Setup → Foundational → US1 (T006-T012 in order, one file) → US2 → Polish.
- T002 and T003 run in parallel with T001.

## Implementation strategy

MVP is US1 (complete node). US2 checks the edges. The lead runs the adversarial check and merges the node into
argument-map.md.
