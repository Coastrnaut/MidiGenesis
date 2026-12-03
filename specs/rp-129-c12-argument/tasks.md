# Tasks: Argument node C12 (RP-129)

**Input**: Design documents from `specs/rp-129-c12-argument/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-082..RP-085 are implemented (converge done).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-129-c12-argument`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`.

## Phase 1: Setup

- [ ] T001 Read the final C12 reasons (`revised_text`, `argument_note`, links with counted/merged status) from `docs/lab/paper/lit/C12.json` and the C12 rows of `docs/lab/paper/claim-evidence-matrix.csv`; note any wording change since planning in `specs/rp-129-c12-argument/trace.md`
- [ ] T002 Read `docs/lab/paper/counterarguments.md` §C12, `docs/lab/paper/experiments.md` §1, §2, §3 (X4) and §4, and `docs/lab/paper/argument-map.md` (read only)

## Phase 2: Foundational

- [ ] T003 Create `specs/rp-129-c12-argument/trace.md` with the trace table header (`sentence # | source type | key or section | counted/merged`)

## Phase 3: User Story 1 - Complete C12 node (P1)

**Goal**: six-field node, <= ~250 words, fully traced, no measured-predictability or music-quality claim.
**Independent test**: quickstart steps 1-5.

- [ ] T004 [US1] Write `docs/lab/paper/argument-nodes/C12.md` using the block of `specs/rp-129-c12-argument/contracts/node.md`: Claim (final) per research D1; Warrant per D2 (merged items marked "(pending re-review)", each such sentence also citing a counted link)
- [ ] T005 [US1] Add Qualifiers (home-field evidence, LLM studies partly preprints, no music-tool measurement, no-resend trades availability) and Strongest counterargument with concession and rebuttal per research D3 to `docs/lab/paper/argument-nodes/C12.md`
- [ ] T006 [US1] Add Experiments per research D4 (X1-X7: no network, no spend, so none tests C12; X4 substrate only; §4 exploratory costs) to `docs/lab/paper/argument-nodes/C12.md`
- [ ] T007 [US1] Fill `specs/rp-129-c12-argument/trace.md`: one row per sentence of the node; 0 untraced

## Phase 4: User Story 2 - Edges (P2)

**Goal**: each edge has target, relation and one-line justification; no circular support.
**Independent test**: contract acceptance item 1 and spec SC-005.

- [ ] T008 [US2] Add Edges per research D5 to `docs/lab/paper/argument-nodes/C12.md` (qualifies C04, C05, C06; depends on C09; depends on C11; depends on C10; contract relations only), each marked proposed, and the line "Check: pending adversarial check (lead)"

## Phase 5: Polish

- [ ] T009 Run quickstart checks in `specs/rp-129-c12-argument/quickstart.md` (fields 6, words <= 275, trace complete, prohibited phrases absent, `argument-map.md` unedited)
- [ ] T010 Record status "implemented, awaiting adversarial check" in `specs/rp-129-c12-argument/trace.md`; leave `checklists/argument.md` open for the reviewer

## Dependencies

- RP-082..RP-085 → Phase 1 → Phase 2 → US1 (T004 → T005 → T006 → T007) → US2 (T008) → Polish. All node writes are to one file: sequential.

## Parallel example

- T001 and T002 (reading) together.

## Implementation strategy

MVP = US1 (node without edges is not mergeable, so US2 follows immediately). Reopen the node if any C12 reason changes at re-review.
