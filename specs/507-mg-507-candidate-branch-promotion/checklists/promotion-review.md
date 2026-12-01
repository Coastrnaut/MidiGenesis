# Requirements Quality Checklist: MG-507 Candidate branch promotion

**Purpose**: Reviewer-owned audit of the requirements (not the implementation) for keeping a selected candidate as a named alternative
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are both selection forms (candidate version and candidate record) and the required expected content identity specified? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK002 - Is "main version unchanged" defined by concrete observables (revision token, branch records, history, undo state)? [Completeness, Spec §FR-004, Clarifications]
- [ ] CHK003 - Are all origin fields enumerated, including which are optional when no candidate record exists? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the behaviour for branches not made from a candidate specified (explicit "no origin")? [Completeness, Spec §US2]

## Requirement Clarity

- [ ] CHK005 - Is the suggested-name rule specified precisely enough to predict the name (pattern, numbering, case rule)? [Clarity, Spec §FR-002, Assumptions]
- [ ] CHK006 - Is "verified" for an origin defined (content re-hashed against the recorded identity)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 - Are the refusal codes consistent with the MG-388 promotion codes the feature reuses? [Consistency, Spec §Error states]
- [ ] CHK008 - Is promoting a rejected candidate consistent with the MG-509 reject-and-retain rule? [Consistency, Spec §Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 - Are success criteria SC-001..SC-003 measurable with a stated comparison (100% of tested promotions/refusals)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK010 - Is SC-004 (one primary action) verifiable without human study? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are durability requirements across reopen stated for the alternative, name, decision and origin? [Coverage, Spec §US2]
- [ ] CHK012 - Are repeated promotion of the same candidate and removed (cleaned-up) candidates addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are read-only workspace and non-person caller refusals specified with "nothing stored"? [Coverage, Spec §US3]

## Non-Functional Requirements

- [ ] CHK014 - Is the absence of network activity and of any provider request stated? [Non-Functional, Spec §Non-goals, §NFR-001]
- [ ] CHK015 - Are privacy limits on stored origin data stated (ids, hashes, labels only; no prompts or credentials)? [Non-Functional, Gap]
- [ ] CHK016 - Are keyboard access and spoken-name requirements specified for the studio entry? [Accessibility, Spec §FR-008]
- [ ] CHK017 - Is lock/revision behaviour stated (no music change, so no lock or stale check needed for the alternative)? [Non-Functional, Spec §FR-007]

## Dependencies and Evidence

- [ ] CHK018 - Is the dependency on MG-497 (browser, concurrent) stated with the fallback entry point? [Dependency, Spec §Assumptions]
- [ ] CHK019 - Is regression of the existing MG-388 promotion explicitly required? [Coverage, Spec §NFR-003]
- [ ] CHK020 - Are the evidence expectations (red log, build, targeted tests, core-only build) traceable to requirements? [Traceability, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
