# Tasks: Remove rounds 4: research's CLAUDE.md section (RP-236)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md. Output `O` = `docs/lab/research-review-audit/rp-236/`.
**Tests**: none requested; quickstart.md checks.

## Phase 1: Setup

- [X] T001 Read CLAUDE.md's research section (heading "Research lead" to the heading "Resume") at the checked-out commit and record that commit; create `O/`

## Phase 2: Foundational

- [X] T002 List every round word in the section by RP-233's terms list and class each as live planning or historical name (research.md D1, D4)

## Phase 3: User Story 1 - proposed wording (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the full proposed section in `O/proposed-research-section.md`, same bullet order and count, owner's words for replacements (D2), dated quotes verbatim
- [X] T004 [US1] Add the change table (bullet, current place, new wording, reason) and the kept-names list to the same file

## Phase 4: User Story 2 - no typed patterns (P2)

**Independent test**: quickstart step 4.

- [X] T005 [US2] Replace the test step's typed command with words and a pointer to the engineering Gates rule, naming MG-1164 as the later named command (D3)

## Phase 5: User Story 3 - commit and confirmation notes (P3)

**Independent test**: quickstart step 5.

- [X] T006 [US3] Add a draft commit message quoting O-18:14 and O-18:15 verbatim (no attribution lines) and the apply check list (data-model "Apply check")

## Phase 6: Apply (blocked)

- [ ] T007 BLOCKED (research lead applies and commits; this agent may not edit CLAUDE.md or commit; RP-233 recorded done first): paste the proposed text into CLAUDE.md's research section in a commit touching CLAUDE.md alone
- [ ] T008 BLOCKED (lead session confirmation per the CLAUDE.md change rule): record the confirmation with its time

## Phase 7: Polish

- [X] T009 Run quickstart.md and record results in `specs/rp-236-remove-rounds-4-research/status.md`

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T009; T007 and T008 wait on blockers.

## Implementation strategy

MVP = US1. US2 and US3 complete the file in the same pass.
