# Tasks: Remove rounds 2 - renames by purpose (RP-234)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-234-remove-rounds-2-renames/`

## Phase 1: Setup

- [X] T001 List the 48 RP-233 live paths from `out/rp-233/inventory.tsv` (kind `path`, class `live`) and confirm none changed since 23c675bff

## Phase 2: User Story 1 - Rename table ready for the gated change (P1)

- [X] T002 [US1] Run the reader search (plan.md Technical Context) for each path and folder group, both full and short path forms, and count readers by kind
- [X] T003 [US1] Decide each row (rename, cannot-move, engineering, RP-237) and write the rename table in `specs/rp-234-remove-rounds-2-renames/plan.md`
- [X] T004 [US1] State what B26 must change and the open route (a)/(b) decision in `specs/rp-234-remove-rounds-2-renames/plan.md`

## Phase 3: User Story 2 - Nothing moves tonight (P1)

- [X] T005 [US2] `git status --short` shows no rename or deletion; write `specs/rp-234-remove-rounds-2-renames/status.md`

## Phase 4: Later (blocked; not run tonight)

- [ ] T006 After the research lead picks route (a) or (b) and B26 has an MG id: rename `docs/lab/round6/power-recheck.md` to `docs/lab/paper/v2/power-recheck.md` with its living and rp-spec readers in one gated change, record in `docs/lab/research-review-audit/rp-234/record.md` (blocked: lead decision, B26)
- [ ] T007 Add allow-list entries for the 45 cannot-move paths (folders `docs/lab/round6/e17-transition-variants/` and `docs/lab/round6/tools/`, reason gated-spec) through RP-233's owner (blocked: RP-233 owner update)
- [ ] T008 Hand `docs/lab/agents/steering/round7-research-design.md` (proposed name `agent-effectiveness-study-design.md`) to engineering and `docs/lab/round6/ledger.json` to RP-237 (blocked: engineering, RP-237)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005. T006-T008 wait on the named blockers. MVP: Phase 2.
