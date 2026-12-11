# Status: RP-219 local Qwen and formats

Date: 2026-12-10 ~20:05 EST. Base: research/paper a410ad038 working tree. Uncommitted (the research lead commits).

## Files written

- `docs/lab/research-review-audit/after-t6/rp-219-local-qwen-formats.md` (protocol: rules, formats, cells Q1-Q4, prompt
  slots, declared analysis C-ENV and C-FMT, empty report)
- `specs/rp-219-local-qwen-formats/` spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, handoff.md,
  status.md, checklists/requirements.md (16/16), checklists/review.md (16/16)

## Tasks

- Done: T001-T008, T014, T015 (quickstart: 4 cells, 2 contrasts, 12 prompt slots, 0 run values).
- Converge: converged, 0 tasks appended.
- Blocked: T010 (lead's DEV prompt ids), T009 (research lead commit after T010), T011-T013 (T6, released binaries,
  local model).

## Findings

- No ABC parser exists in `src/`; unless a native converter ships, Q3/Q4 will be `not_run (no released converter)`
  and C-FMT reduces to a stated not_run. Engineering is asked in handoff.md.

## Analyze

12 FR and 4 SC covered by tasks; 0 critical/high/medium; 1 low (FR numbering order).
