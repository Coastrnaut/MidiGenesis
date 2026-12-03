# Tasks: Argument node C14 (RP-131)

**Input**: Design documents from `specs/rp-131-c14-argument/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/node.md, quickstart.md
**Tests**: none requested; validation by quickstart.md checks.
**Order**: runs after RP-090..RP-093 implement (Phase B, after the lead's "proceed").

## Phase 1: Setup

- [X] T001 Confirm `docs/lab/paper/argument-nodes/` exists and `docs/lab/paper/argument-nodes/C14.md` does not; the new file is the only one touched in that folder

## Phase 2: Foundational

- [X] T002 Collect the node's sources: final C14-R1..R4 links and argument notes from `docs/lab/paper/lit/C14.json` (counted per `docs/lab/paper/claim-evidence-matrix.csv`; revision-3 merges noted as unreviewed), the C14 entry of `docs/lab/paper/counterarguments.md`, X7 from `docs/lab/paper/experiments.md`, pillar P5 and dependency lines from `docs/lab/paper/argument-map.md`, and the format of `docs/lab/paper/argument-nodes/C03.md`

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
