# Tasks: RP-161 Round 6 agent prompts

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md

## Phase 1: Setup

- [ ] T001 Write the helper brief with the fixed file format (brief sections, '### 1. /speckit-specify' .. '### 8. /speckit-converge' fenced blocks) in the session scratchpad

## Phase 2: US1 one-file start

- [ ] T002 [P] [US1] Draft docs/lab/round6/prompts/R6-NNN.md for each phase group by parallel helpers from ledger-proposal.json, inventory.md and experiments-r6.md
- [ ] T003 [US1] Run docs/lab/round6/tools/validate_round6.py prompt checks (sections, 8 anchors in order, implement prompt names Release + core-release presets, -j 8, no Debug core; checklist-before-analyze rule; experiment prompts name seeds, pinned binaries, diagnostics-not-quality, null reporting and the owner cap)

## Phase 3: US2 scientific content

- [ ] T004 [US2] Spot-read at least one experiment prompt per phase against its experiments-r6.md entry and fix mismatches in docs/lab/round6/prompts/

## Phase 4: Polish

- [ ] T005 Quality-gate scan; update docs/lab/round6/ledger.json RP-161 and specs/rp-161-round6-prompts/status.md

## Dependencies

Cross-feature order: RP-160 (feature table) -> RP-162 (experiments) -> RP-161 (prompts) -> RP-159 (plan, coverage). Within this feature, phases run in order.

## Implementation strategy

MVP = US1; later stories are passes over the same document.
