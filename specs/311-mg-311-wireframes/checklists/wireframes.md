# Wireframe Requirements Quality Checklist: MG-311

**Purpose**: Unit tests for the MG-311 requirements
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all seven screens and both sizes enumerated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the global header elements required on every screen, with the first-run exception stated? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are recovery safe choices (inspect, resume, restore as new, export) and the absence of a destructive default required? [Coverage, Spec §US2, §FR-007]
- [ ] CHK004 - Are keyboard routes (workspace shortcuts, level switch, command search) required in annotations? [Gap, Spec §FR-010]
- [ ] CHK005 - Is draft vs accepted state required to be visible on workspace wireframes with text and shape? [Gap, Spec §FR-011]

## Requirement Clarity

- [ ] CHK006 - Is the responsive difference between 1280x720 and 1920x1080 defined as a rule rather than "responsive"? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "annotation" defined with action, result and capability reference? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is "hand-authored" defined in a way that excludes screenshots, exports and third-party artwork? [Clarity, Spec §Clarifications, §FR-009]

## Requirement Consistency

- [ ] CHK009 - Do the wireframe regions match the MG-309 workspace region definitions? [Consistency, Spec §US1]
- [ ] CHK010 - Do wireframe labels use MG-310 glossary terms (e.g. Tasks, Alternatives, Proposal)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 - Are SC-001..SC-003 checkable without human judgement? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Cases

- [ ] CHK012 - Is the behaviour for panels that do not fit at 1280x720 defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is an error banner (what is safe, what is not saved, what to do) shown in at least one wireframe? [Gap, Spec §FR-012]

## Non-Functional, Privacy, Evidence

- [ ] CHK014 - Is the minimum text size and non-colour status requirement stated as a design target, not a conformance claim? [Clarity, Spec §Clarifications]
- [ ] CHK015 - Is the first-run requirement explicit that provider setup sends nothing until consent? [Coverage, Spec §FR-007]
- [ ] CHK016 - Is it explicit that wireframes are not evidence of usability? [Assumption, Spec §Assumptions]

## Notes

- Gaps resolved by adding FR-010 (keyboard routes annotated per workspace), FR-011 (draft/accepted indicator in header) and FR-012 (one error banner example in the recovery wireframe using MG-313 structure).
