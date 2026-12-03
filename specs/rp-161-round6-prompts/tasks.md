# Tasks: RP-161 Round 6 agent prompts

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md

## Phase 1: Setup

- [x] T001 Fix the section format in the renderer docs/lab/round6/tools/build_proposal.py (one file; '## R6-NNN - Name' sections with brief bullets, '#### 1. /speckit-specify' .. '#### 8. /speckit-converge' fenced blocks)

## Phase 2: US1 one-file start

- [x] T002 [US1] Render docs/lab/round6/prompts.md (one file, one section per feature) with docs/lab/round6/tools/build_proposal.py from the feature and experiment table
- [x] T003 [US1] Run docs/lab/round6/tools/validate_round6.py prompt checks (sections, 8 anchors in order, implement prompt names Release + core-release presets, -j 8, no Debug core; checklist-before-analyze rule; experiment prompts name seeds, pinned binaries, diagnostics-not-quality, null reporting and the owner cap)

## Phase 3: US2 scientific content

- [x] T004 [US2] Spot-read at least one experiment prompt per phase against its experiments-r6.md entry and fix mismatches in the table in docs/lab/round6/tools/build_proposal.py and re-render docs/lab/round6/prompts.md

## Phase 4: Polish

- [x] T005 Quality-gate scan; update docs/lab/round6/ledger.json RP-161 and specs/rp-161-round6-prompts/status.md

## Dependencies

Cross-feature order: RP-160 (feature table) -> RP-162 (experiments) -> RP-161 (prompts) -> RP-159 (plan, coverage). Within this feature, phases run in order.

## Implementation strategy

MVP = US1; later stories are passes over the same document.
