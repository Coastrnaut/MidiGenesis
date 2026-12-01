# Approval Inbox Requirements Quality Checklist: MG-454

**Purpose**: Reviewer audit of the MG-454 requirements (sorting, approve/reject/compare, durability, person-only decisions, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all kinds of waiting items enumerated (plans, candidates, milestones) with the sessions they come from? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all fields of an item listed, including provenance and stale state? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the decisions available per item kind defined (revise not for milestones)? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is the sort order fully specified with tie-breakers? [Clarity, Spec §FR-002]
- [x] CHK005 - Is "decided" defined precisely for candidates? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "stale" defined relative to the session's branch head? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the branch an approval changes stated per session mode? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Do approve/reject requirements reuse the existing mode decisions instead of defining a parallel path? [Consistency, Spec §FR-004]
- [x] CHK009 - Is the stage mapping consistent with the session plan's stages? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK010 - Can the ordering and field oracle of SC-001 be checked against a written fixture? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "durable" measurable as decisions present after reopen? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are requirements defined for an item decided elsewhere before the person acts? [Coverage, Spec §FR-005]
- [x] CHK013 - Are empty-inbox and unreadable-session states specified? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are read-only workspace behaviours specified? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is comparison of candidates with different base versions addressed? [Edge Case, contracts]

## Non-Functional Requirements

- [x] CHK016 - Is "no provider request, dispatch intent or attempt" stated for listing, comparing and deciding? [Security, Spec §NFR-001]
- [x] CHK017 - Are keyboard access, spoken names and colour-independent row text required? [Accessibility, Spec §FR-003, §FR-008]
- [x] CHK018 - Are measures labelled as estimates with unknown kept unknown? [Honesty, Spec §FR-006]

## Dependencies, Assumptions and Evidence

- [x] CHK019 - Are the MG-455 (detail), MG-456 (correction) and MG-497.. (audition) boundaries documented? [Dependency, Spec §Non-goals]
- [x] CHK020 - Are the guided/collaborative/autonomous decision regressions named as unaffected? [Regression, Gap]

## Notes

- Agent review pass 2026-12-01: CHK020 gap resolved with a regression assumption in the spec. Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline panels and core checks only; shell docking and provider rationale recording are follow-ups noted in the merge
