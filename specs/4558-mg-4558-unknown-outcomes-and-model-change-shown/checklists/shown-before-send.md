# Shown-before-send checklist: unknown outcomes and model changes (MG-4558)

**Purpose**: unit tests for the requirements of what the person sees before a send, and that nothing is resent
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 - Is "request with no known outcome" defined by its journal state? [Completeness, Spec §Words]
- [ ] CHK002 - Are all places of the count named (full text, tooltip, accessible description) and the compact text's exclusion stated? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK003 - Are both send starts (composer session, workbench run) covered for model change lines? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the session record's new field defined? [Completeness, data-model]

## Requirement Clarity

- [ ] CHK005 - Is "model change" defined by profile, model and mock flag? [Clarity, Spec §Words]
- [ ] CHK006 - Are the moments the count is read listed? [Clarity, Spec §FR-007]
- [ ] CHK007 - Is "before a send" exact (before the coordinator's first request)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 - Does "no new question" agree with the revision panel's existing gate? [Consistency, Spec §Clarifications, Assumptions]
- [ ] CHK009 - Is the folder-wide count consistent with US1-3 (settling lowers it)? [Consistency, Spec §US1]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are classic projects, offline routes, several roles and mock changes covered? [Coverage, Spec §Edge Cases]
- [ ] CHK011 - Is closing before Start covered with nothing sent or recorded? [Recovery, Spec §User paths]

## Non-functional

- [ ] CHK012 - Is it stated that nothing is resent and no provider switched? [Consent, Spec §FR-005]
- [ ] CHK013 - Are the built words reused, so no new translation is needed? [Localization, Spec §Clarifications]

## User paths (B13.6)

- [ ] CHK014 - Do both paths run the window offscreen with a NOT control and a KILL step? [Traceability, Spec §User paths]
- [ ] CHK015 - Does each FR and SC name its test and planted fault? [Traceability, Spec §Tests and planted faults]

## Dependencies and promise texts

- [ ] CHK016 - Are the promise texts for converge listed with their test? [Traceability, Spec §Assumptions]
- [ ] CHK017 - Which public page names this behaviour, and does it change with this feature? [Gap]

## Notes

- `/speckit-implement` reads these markers and does not change them.
