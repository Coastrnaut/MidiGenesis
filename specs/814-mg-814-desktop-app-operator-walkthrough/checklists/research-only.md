# Research-only Requirements Quality Checklist: Desktop-app operator walkthrough

**Purpose**: Unit tests for the requirements of a documentation feature with docs checks (MG-814, R6-197)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean the work is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are both forms (desktop app and terminal) required for every step, not only some? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the full cycle (scaffold, edit, freeze, plan, run, verify, replay, report) listed as required steps? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the four reading sections named exactly, so a test can find them? [Completeness, Spec §US3]
- [x] CHK004 - Are the output locations (transcripts, locks, results) named with their paths? [Completeness, Spec §US3]

## Requirement Clarity

- [x] CHK005 - Is "existing command" defined by its sources (wrapper verbs and options, runner, catalog, skill folders)? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "install step" made concrete with example commands? [Clarity, Spec §US2]
- [x] CHK007 - Is "settings edit" bounded so that naming `.claude/skills/` as a place to read is allowed? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Is the citation condition stated (identical agent-free replay and equality with the pipeline result)? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK009 - Do the planted defects in SC-003 match the two tests' scopes in FR-004, FR-005 and FR-008? [Consistency]
- [x] CHK010 - Is the skill list in FR-003 consistent with the skills that exist after MG-752 and MG-810? [Consistency, Spec §FR-003]
- [x] CHK011 - Are the clarification answers (desktop first, no live session, offline) reflected in FR-002, FR-004 and FR-007? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Is each success criterion countable (percent of steps, percent of commands, count of findings)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK013 - Is the exact ctest line given for the tests? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is the behaviour without a built midigenesis_ws defined (skip line, other checks still run)? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the behaviour when a skill is later renamed defined? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are placeholder command lines covered (sample values)? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Offline

- [x] CHK017 - Is the offline rule explicit (offline, mock, replay providers; no outbound connection; 0 USD)? [Spec §FR-007]
- [x] CHK018 - Is it stated that the mock arm is a pipeline check, never model evidence? [Spec §FR-007, Clarifications]
- [x] CHK019 - Is it stated that nothing is installed in any worktree and engineering sessions are unaffected? [Spec §FR-007, Clarifications]
- [x] CHK020 - Are the evidence logs named (the two CTest logs)? [Traceability, Spec §SC-004, plan Testing]

## Notes

- Reviewed against spec.md, plan.md and contracts/ on 2026-12-06: 20/20 met, no spec change needed.
