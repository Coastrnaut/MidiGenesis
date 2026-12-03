# Tasks: Argument node C17 (RP-134)

**Input**: Design documents from `specs/rp-134-c17-argument/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" and after RP-102..RP-105 are implemented (their final reason
texts and argument notes are in `docs/lab/paper/lit/C17.json`).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-134-c17-argument`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c17/`.

## Phase 1: Setup

- [X] T001 Confirm `docs/lab/paper/argument-nodes/C17.md` does not exist yet and that RP-102..RP-105 tasks.md converge sections say "implemented, awaiting re-review"; stop and report otherwise
- [X] T002 Create `specs/rp-134-c17-argument/trace.md` with header `| node statement | source | counted / pending re-review |`

## Phase 2: Foundational

- [X] T003 Extract into `sk-c17/rp134-inputs.md`: the C17 `revised_claim` and the four final reason texts and argument notes from `docs/lab/paper/lit/C17.json`; counted links per reason from `docs/lab/paper/claim-evidence-matrix.csv` and merged-pending items (revision 3, `review_status` "awaiting re-review"); the C17 entry of `docs/lab/paper/counterarguments.md`; X1, X2, X3, X6 results from `docs/lab/paper/experiments.md`; pillar P1 and dependencies from `docs/lab/paper/argument-map.md`; the format of `docs/lab/paper/argument-nodes/C01.md`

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
