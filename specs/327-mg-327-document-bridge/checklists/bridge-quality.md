# Requirements Quality Checklist: MG-327 Document bridge

**Purpose**: Reviewer audit of the document bridge requirements (shared base revision and lock checks, regression,
durability, human control, privacy, accessibility, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md) | [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated items stay unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Is the single commit path required for every studio mutation (edit, lock, undo, redo, approval, set composition)? [Completeness, Spec §FR-002, §FR-005, §FR-006]
- [ ] CHK002 - Is the source of an approval's base token specified, including that the head token is never substituted? [Completeness, Spec §Clarifications, §FR-005]
- [ ] CHK003 - Are the refusal categories enumerated (stale, locked, not permitted, read-only, no change, storage)? [Completeness, Spec §FR-007]
- [ ] CHK004 - Is the behaviour after another writer commits defined (refresh, notification count)? [Completeness, Spec §FR-008]
- [ ] CHK005 - Are export semantics from an attached document defined so exports cannot become a second authority? [Completeness, Spec §FR-012]

## Requirement Clarity

- [ ] CHK006 - Is "lock change" distinguished from a manual edit by an objective rule (lock summary differs)? [Clarity, Spec §Clarifications, §FR-004]
- [ ] CHK007 - Is "exactly one version per gesture" stated measurably? [Clarity, Spec §SC-005]
- [ ] CHK008 - Is the scope of the undo list (session only, bounded) explicit? [Clarity, Spec §Clarifications, data-model]

## Requirement Consistency

- [ ] CHK009 - Do manual edits and approvals reference the same lock rule and the same stale rule without a second check path? [Consistency, Spec §User Story 2, §User Story 3]
- [ ] CHK010 - Are undo/redo lock semantics consistent with the service rule that only the person changes locks? [Consistency, Spec §Edge Cases, §FR-006]
- [ ] CHK011 - Is the legacy-mode token consistent with the attached-mode stale semantics for the composer session? [Consistency, plan §Complexity]

## Acceptance Criteria Quality

- [ ] CHK012 - Can SC-001..SC-005 be evaluated by automated tests without human judgement? [Measurability, Spec §Success Criteria]
- [ ] CHK013 - Is the reopen comparison defined as byte-identical canonical form? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are read-only (second instance) requirements defined? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Are storage-failure requirements defined (no version, sticky error, previous head shown)? [Exception Flow, Spec §Edge Cases]
- [ ] CHK016 - Is a malformed or empty base token addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the no-change gesture addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK018 - Are no-network and no-credential/no-path requirements stated? [Security, Spec §FR-014]
- [ ] CHK019 - Are accessibility and keyboard requirements stated for refusal messages and shortcuts? [Accessibility, Spec §FR-013]
- [ ] CHK020 - Is the GUI-thread transaction size bounded and is moving to the writer queue documented as follow-up? [Performance, plan §Thread and transaction boundaries]
- [ ] CHK021 - Is durability scope explicit (committed versions only; checkpoints and debounce deferred)? [Durability, Spec §Assumptions, §Non-goals]

## Dependencies, Regression and Evidence

- [ ] CHK022 - Are the legacy-mode regression expectations (existing GUI tests unchanged) explicit? [Regression, Spec §FR-009, §SC-004]
- [ ] CHK023 - Are dependencies on MG-320/322/323/325/326 and deferrals to MG-328..MG-334 listed? [Dependency, Spec §Design basis, §Non-goals]
- [ ] CHK024 - Is it stated that all evidence is automated and no human or listening evidence is claimed? [Evidence, plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
