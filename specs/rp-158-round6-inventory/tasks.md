# Tasks: RP-158 Round 6 inventory

**Input**: design documents in `specs/rp-158-round6-inventory/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/inventory-format.md, quickstart.md

## Phase 1: Setup

- [x] T001 Create research ledger with RP-158..RP-162 in docs/lab/round6/ledger.json (RP schema `midigenesis.paper.ledger.v1`)
- [x] T002 Write the shared helper brief (row format per contracts/inventory-format.md) in the session scratchpad `inv/BRIEF.md`

## Phase 2: Foundational

- [x] T003 Write the format checker specs/rp-158-round6-inventory/contracts/check_inventory.py (20 claims, 4 rows each, no empty cell, type in {software-missing, experiment-missing, both, none, literature-only}, roll-up equals recount)
- [x] T004 [P] Write the inventory header in docs/lab/round6/inventory.md: pinned revision f008bc68, sources, gap-type legend, Round 5 status snapshot from origin/main .autonomy/ledger.json (4 of 32 passed on 2026-12-03)

## Phase 3: User Story 1 - every paper-vs-software gap (P1)

**Goal**: 80 reason rows plus 20 claim blocks. **Independent test**: checker passes; any CXX-RY row has all six cells.

- [x] T005 [P] [US1] Gather P1 rows (C01, C02, C03, C17) into scratchpad inv/P1.md
- [x] T006 [P] [US1] Gather P2 rows (C15, C16, C18) into scratchpad inv/P2.md
- [x] T007 [P] [US1] Gather P3 rows (C04, C05, C06) into scratchpad inv/P3.md
- [x] T008 [P] [US1] Gather P4 rows (C07, C08, C09, C20) into scratchpad inv/P4.md
- [x] T009 [P] [US1] Gather P5a rows (C10, C11, C12) into scratchpad inv/P5a.md
- [x] T010 [P] [US1] Gather P5b rows (C13, C14, C19) into scratchpad inv/P5b.md
- [x] T011 [US1] Assemble claim sections in pillar order into docs/lab/round6/inventory.md, normalising column (e) to the five types
- [x] T012 [US1] Spot-check >=20 cited `path:line` (>=1 per claim) at f008bc68 and record results in the "Citation spot-check" section of docs/lab/round6/inventory.md

- [x] T012a [US1] Cross-check SC-005: every red-team reason with verdict not "stands" and every latest-review missing-measurement finding about the system maps to a row of docs/lab/round6/inventory.md; record the mapping count in the Citation spot-check section

## Phase 4: User Story 2 - Round 5 coverage (P2)

**Independent test**: every row's column (f) is an MG ID with full/partial or "-".

- [x] T013 [US2] Cross-check column (f) against docs/round5/round5-plan.md acceptance text; mark "planned full|partial" in docs/lab/round6/inventory.md

## Phase 5: User Story 3 - roll-up (P3)

**Independent test**: roll-up counts equal the checker's recount.

- [x] T014 [US3] Write Roll-up, Cross-cutting gaps and Candidate Round 6 work (each with claims served and falsifying result) in docs/lab/round6/inventory.md

## Phase 6: Polish

- [x] T015 Run the checker and `python -I scripts/quality_gate.py scan`; grep the inventory for quality/listening/participant claims (FR-007); confirm no product diff (quickstart step 4)
- [x] T016 Update docs/lab/round6/ledger.json (RP-158 status, evidence) and specs/rp-158-round6-inventory/status.md; commit and push on claude/research-round6-plan-582249

## Dependencies

T001-T004 → T005-T010 (parallel) → T011 → T012, T012a, T013 → T014 → T015 → T016.

## Parallel example

T005..T010 run as six read-only helpers at once (already launched).

## Implementation strategy

MVP = US1 (rows). US2 and US3 are document passes over the same file.

## Phase 7: Convergence

- [x] T017 Verify SC-005 reason by reason: each red-team reason with a verdict other than "stands" is reflected in its own reason row (d) or the claim-level gaps of docs/lab/round6/inventory.md, and record the count per SC-005 (partial)

## Phase 8: Gate status refresh (2026-12-03, origin/main ef73eb90)

- [x] T018 [US2] Verify MG-612..643 states in `.autonomy/ledger.json` at origin/main ef73eb90 (28 of 32 pass; MG-638, MG-639, MG-643 pending; MG-642 in progress) and add a dated gate status update to docs/lab/round6/inventory.md (top bullet plus a note under each helper-note block that uses "in tree" or "merged, unrecorded"), keeping the historical text and every "not evaluated"/"unmeasured" gap unchanged
- [x] T019 [US2] Append a dated note to the Baseline line of docs/lab/round6/round6-plan.md that "merged-not-gated" is superseded by the ef73eb90 gate (note only; the file is rendered by docs/lab/round6/tools/build_proposal.py, so the note must be carried into the generator before the next re-render)
- [x] T020 Run `python -I specs/rp-158-round6-inventory/contracts/check_inventory.py docs/lab/round6/inventory.md`, `python -I docs/lab/round6/tools/validate_round6.py` and `python -I scripts/quality_gate.py scan` (all clean)
