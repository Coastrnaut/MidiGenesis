# Inline Correction Requirements Quality Checklist: MG-456

**Purpose**: Reviewer audit of the MG-456 requirements (child candidate not overwrite, lineage, locks, scope, durability, person-only, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Is the order "request stored first, child only after every check" specified? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Are both scopes (instruction on the parent's music, task scope on the base) required? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK003 - Are the stored lineage contents (parent, child, request) defined? [Completeness, Spec §FR-006]
- [x] CHK004 - Are the offline correction kinds and amount ranges enumerated? [Completeness, Spec §FR-008, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "preserved original" defined measurably (byte-identical records, still approvable)? [Clarity, Spec §FR-005, §SC-001]
- [x] CHK006 - Is the base version of the child stated? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "equal to an existing candidate" defined and distinguished from an idempotent repeat? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK008 - Are lock rules consistent with MG-443/MG-362 (one shared check)? [Consistency, plan.md]
- [x] CHK009 - Is the child approval path the same person-only compare-and-commit as for any candidate? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001..SC-003 be checked by record comparisons and counts? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are corrections of corrections (chains) and cycle prevention addressed? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the partial-failure case (child stored, link not stored) specified with its outcome? [Recovery, plan.md]
- [x] CHK013 - Are read-only workspaces and unknown requests addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the role of a child candidate (same as the parent) specified? [Coverage, Spec §Assumptions]

## Non-Functional Requirements

- [x] CHK015 - Is "no provider request" stated? [Security, Spec §NFR-001]
- [x] CHK016 - Are privacy limits on stored requests stated? [Privacy, Spec §NFR-002]
- [x] CHK017 - Are keyboard access and spoken names required, with the "original stays unchanged" message? [Accessibility, Spec §FR-010]

## Dependencies, Assumptions and Evidence

- [x] CHK018 - Are MG-453 (instructions), MG-455 (detail) and MG-457 (variants) boundaries documented? [Dependency, Spec §Non-goals]
- [x] CHK019 - Are candidate store and guided decision regressions named as unaffected? [Regression, Gap]

## Notes

- Agent review pass 2026-12-01: CHK012 resolved in plan.md (documented limitation); CHK019 resolved with a regression assumption in the spec. Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline panels and core checks only; shell docking and provider rationale recording are follow-ups noted in the merge
