# Build Requirements Quality Checklist: MG-810 project skills and runbooks

**Purpose**: Unit tests for the requirements of the skills and their governance checks
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all three skills and the runbook folder named with exact paths? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content every runbook must carry (entries, plan command, expected exits, report) listed? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the stop rules the run skill must state enumerated rather than referenced only? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the planted defects each check must catch listed? [Completeness, Spec §SC-003]

## Requirement Clarity

- [x] CHK005 - Is "command line" defined (which lines of a skill are parsed, and how placeholders are handled)? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is "the R6-076 registry" pinned to a file and is "offline entry" defined by a field? [Clarity, Spec §Assumptions]
- [x] CHK007 - Is the source of the family list unambiguous, given the registry has no family field? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is it clear how runbooks enter the transcript record when the header lists only SKILL.md files? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK009 - Do the frontmatter rules (name and description only) agree with the other r6-* skill in the repository? [Consistency, Spec §FR-002]
- [x] CHK010 - Are the provider forms in the skills consistent with the client's offline rule (offline, mock, replay)? [Consistency, Spec §FR-008]
- [x] CHK011 - Do the CTest names agree across spec, plan and contract? [Consistency, Spec §SC-004]

## Acceptance Criteria Quality

- [x] CHK012 - Is coverage measurable as a count against the registry at check time? [Measurability, Spec §SC-001]
- [x] CHK013 - Is the behaviour without a built studio host stated for the checks that need one? [Measurability, Gap]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are a new uncovered registry entry and a doubly covered entry both addressed? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Is the plan-only and replay-only flow specified with their allowed commands? [Coverage, Spec §US2]
- [x] CHK016 - Is the pre-build status of MG-786 and its effect on the checks recorded? [Dependency, Spec §Edge Cases]

## Non-Functional, Privacy and Offline Rules

- [x] CHK017 - Are no-resend, no-retry and no-silent-switch rules stated for what the skills tell a session? [Gap, Spec §FR-004]
- [x] CHK018 - Is it stated that no hook, settings change or tool restriction is required? [Completeness, Spec §FR-002]
- [x] CHK019 - Is the evidence file and who writes it named? [Traceability, Spec §Assumptions]

## Review (2026-12-06)

All 19 items met after spec edits: FR-004 enumerates the guide's stop rules with no retry, no resend and no provider
switch (CHK003, CHK017); FR-005 defines a command line and the no-host behaviour (CHK005, CHK013); Assumptions define an
offline entry by its `cost` field (CHK006).
