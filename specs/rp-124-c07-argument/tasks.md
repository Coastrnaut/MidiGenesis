# Tasks: Argument node C07 (RP-124)

**Input**: Design documents from `specs/rp-124-c07-argument/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/node.md, quickstart.md
**Tests**: none requested; validation by quickstart.md checks.
**Order**: runs after RP-062..RP-065 implement (Phase B, after the lead's "proceed").

## Phase 1: Setup

- [ ] T001 Create `docs/lab/paper/argument-nodes/` if absent (the file `docs/lab/paper/argument-nodes/C07.md` is new; no other file in that folder is touched)

## Phase 2: Foundational

- [ ] T002 Collect the node's sources: final C07-R1..R4 links and argument notes from `docs/lab/paper/lit/C07.json` (counted per `docs/lab/paper/claim-evidence-matrix.csv`, revision-3 merges noted as unreviewed), the C07 entry of `docs/lab/paper/counterarguments.md`, X4 from `docs/lab/paper/experiments.md`, pillar and dependency lines from `docs/lab/paper/argument-map.md`; ignore the stale `closest_work`/`gaps` text of `lit/C07.json`

## Phase 3: User Story 1 - Reader sees why C07 holds and how far (P1)

**Goal**: six-field node <= 275 words. **Independent test**: quickstart steps 1, 2 and 4.

- [ ] T003 [US1] Write `## C07` and **Final wording** in `docs/lab/paper/argument-nodes/C07.md`: one sentence, preservation only (accepted state unchanged when proposals are stale or touch protected units), refusal cost kept; no durability, completion, merging or quality claim
- [ ] T004 [US1] Write **Warrant**: R1 detects invalidated proposals at the checked granularity; R2 refused proposals leave no partial change (in memory; storage only if correctly implemented); R3 protects locked units; R4 follows from R1/R2; mechanism indirect (transactions, groupware), observed directly but narrowly (SeraEdit, IteraSong, MOODS)
- [ ] T005 [US1] Write **Qualifiers**: one single-author study covers R1-R4 on constructed faults; no crash-time or persistent-lock study; per-role/per-patch protection; invalid proposals covered only by general abort behaviour; Gray, Haerder-Reuter and Pillai shared with C09
- [ ] T006 [US1] Write **Counterargument**: `counterarguments.md` C07 (conservatism; protection-versus-completion; contention; merging); concede SeraEdit 34/110 and 73 vs 105 and contention cost; rebut scope (preservation, not completion or the only design); cite Bailis et al. with "(unreviewed)" only if RP-062 merged it
- [ ] T007 [US1] Write **Experiments**: X4 only (stale 80/80, locked 80/80, invalid 80/80 refused with state unchanged, controls 80/80 accepted; 8/8 workspaces, Wilson 0.68-1.00) with limits: single process, no AI actor, no concurrency, no crash test, false refusals under locks untested, harness committed after the run

## Phase 4: User Story 2 - Edges fit the thesis (P2)

**Goal**: edges named by claim ID. **Independent test**: quickstart step 3.

- [ ] T008 [US2] Write **Edges** in `docs/lab/paper/argument-nodes/C07.md`: C05 depends on C07 (tool proposals safe because edits are transactional); C06 relies on preserved accepted state; C09 shares Gray, Haerder-Reuter and Pillai (not independent; versioning complements refusal); C20 pillar P4 reproducible state; confirm or correct each against `argument-map.md`

## Phase 5: Polish

- [ ] T009 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-124-c07-argument/contracts/node.md` (<= 275 words, six fields in order, every cited work counted or marked unreviewed, quotes < 15 words); shorten fields, never drop them
- [ ] T010 Confirm no other file changed (`argument-map.md`, `counterarguments.md`, `lit/C07.json`, manuscript untouched); record "node written, awaiting the lead's adversarial check"

## Dependencies

RP-062..RP-065 T-final → T001-T002 → US1 (T003-T007, same file, sequential) → US2 (T008) → T009-T010.

## Implementation strategy

MVP = US1 (the node's argument). US2 adds the edges for the lead's merge.
