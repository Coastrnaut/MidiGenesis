---
description: "Tasks for RP-202 B2 money-safety independent ST/RT proof"
---

# Tasks: B2 money-safety independent ST/RT proof (RP-202)

**Input**: `specs/rp-202-b2-money-safety-independent/` (spec.md, plan.md, research.md, data-model.md, contracts/proof-and-table.md, quickstart.md)
**Tests**: quickstart.md counts. Doc-only: no builds, binaries, sends.
**P** = `docs/lab/research-review-audit/rp-202/st-money-proof.md`; **F** = `docs/lab/research-review-audit/rp-202/fixture-review.md`

## Phase 1: Setup

- [x] T001 Create folder `docs/lab/research-review-audit/rp-202/` and the header of P (inputs with commits: design v6.5 f8ed5578f, steer 844e3741f, b98 part 3 673d6cf73, b113 0be704f28; role ST; outcome-blind statement)

## Phase 2: Foundational

- [x] T002 Write P sections Scope, Notation (pots, S, H, R, kappa, U, C, w_ue, B_ue, integer micro-USD, rounding directions) and Premises P1-P8 of research.md R2, each with cite or "not stated in v6.5"

## Phase 3: User Story 1 - ST proof (P1) MVP

Goal: numbered lemmas, theorem, failure-class map. Independent test: quickstart.md steps 1, 2.

- [x] T003 [US1] Write lemmas for the five transitions (reserve, dispatch, settle, hold, release) and the per-cell bound with rounding (rho = 144 at N = 3, 192 at N = 4) in P, each with `Cite:` file:line and a fixture class
- [x] T004 [US1] Write lemmas for crash recovery, killed child, contention (lock), partial write / disk full / corrupt journal, overflow, price change, 429 vs refusal in P, each with cite and fixture class; state the NE6' pair-within-block mapping
- [x] T005 [US1] Write the theorem (per pot, operating pots <= 400,000,000 - X, total <= 400,000,000), the table-error lemma (one unchecked block, g_max = 1 + X/max(20U, 2sU_dev, 16U_pilot, V), single X draw), the cap scope (usage before tax) and a Numbers section (integer micro-USD at the stated edges) in P
- [x] T006 [US1] Write the failure-class map (ten steer §9 classes -> lemma/premise), the Open premises list, and the RT section table (one row per lemma, verdict "to be done by a non-writer reviewer") in P
- [ ] T007 [US1] RT check of P recorded per lemma with line cites [blocked: needs an RT reviewer who wrote neither P, MG-1079 003 nor MG-1152]
- [ ] T008 [US1] EL re-run of each lemma against its named fixture id recorded in P [blocked: lead's fixture logs; a non-writer EL]

## Phase 4: User Story 2 - fixture review table (P2)

Goal: ten class rows plus mapped §21 item 3 fixtures, all OPEN. Independent test: quickstart.md steps 3, 4.

- [x] T009 [US2] Write F with the contract header, rows 1-10 (steer §9 classes; evidence required; lemma; log columns empty; sends; integer amounts; verdict OPEN "log absent"), the additional-fixture table mapping every v6.5 §21 item 3 fixture (lines 525-538), and the counts line
- [ ] T010 [US2] Review each class's log and record path, commit, sha256, sends (must be 0), integer amounts and verdict in F [blocked: MG-1079 FR-002/003 fixture logs, MG-1127 AC logs, MG-1150/1151 NE6' logs; non-writer reviewer]

## Phase 5: User Story 3 - handoffs (P3)

- [x] T011 [P] [US3] Write `specs/rp-202-b2-money-safety-independent/handoff-engineering.md`: per class, the fixture the lead must run on the exact Windows binary, the log fields research reviews (0 sends, integer amounts, journal states), and the lemma it exercises
- [x] T012 [P] [US3] Write `specs/rp-202-b2-money-safety-independent/handoff-rp190.md`: premises not stated in v6.5 (at least P5, cell stop counts held requests at w_ue) with the line each would amend

## Phase 6: Polish

- [x] T013 Run quickstart.md steps 1-6 and record results in `specs/rp-202-b2-money-safety-independent/status.md`, including FR-010 (inputs read; no cells file, MidiGenesis-out, rulings, RC1 result or holdout path) and SC-005 (scope)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T009 -> T013; T011, T012 after T006. T007, T008, T010 blocked as named.

## Parallel examples

T011 and T012 touch different files.

## Implementation strategy

MVP = US1 (the proof text, the research half of B2). US2 makes the fixture side checkable as logs land.

## Phase 7: Convergence

- [x] T014 Align `specs/rp-202-b2-money-safety-independent/research.md` R2 with the proof's premise list (add P9 settlement exactly once / held never freed, P10 partial line quarantined; note P3's unstated lock-release clause) per plan: research R2 (partial)
