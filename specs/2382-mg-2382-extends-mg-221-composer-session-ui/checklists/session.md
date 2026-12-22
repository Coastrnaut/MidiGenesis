# Session Requirements Checklist: MG-2382

**Purpose**: Requirements quality for the tools on/off comparison, staged-plan contracts, pending after cancel and planted variants
**Created**: 2026-12-22
**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are the fields of the comparison report (range, per-arm counts, identical flag, verdict) all named? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the six staged-plan contracts listed individually? [Completeness, Spec §US2]
- [ ] CHK003 Are the post-cancel obligations (status kept, document unchanged, no role runs, still approvable) all stated? [Completeness, Spec §FR-005]
- [ ] CHK004 Is a planted variant defined for each acceptance criterion? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "event-identical" defined with the exact fields compared and the range rule? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "accepted change" defined (which proposal, how approved)? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the tools-off arm defined by a named switch rather than "tools off"? [Clarity, Spec §Clarifications]
- [ ] CHK008 Is the verdict wording given verbatim? [Clarity, Spec §US1]

## Requirement Consistency

- [ ] CHK009 Does the cancel status text in Story 3 match the panel's existing wording? [Consistency, Spec §US3]
- [ ] CHK010 Are the bars named in the verdict consistent with the range rule (union of both arms)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 Are success criteria countable (6 of 6, 3 of 3, 100 %, 0 roles)? [Measurability, Spec §SC-001..004]
- [ ] CHK012 Is the difference listing bounded (20 lines, then a count)? [Measurability, Spec §FR-002]

## Scenario and Edge Case Coverage

- [ ] CHK013 Is the case of an arm staging nothing addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is cancel during an in-flight request explicitly out of scope with its owner named? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Are differing bar ranges between arms addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 Are read-only, offline and no-provider constraints stated for the comparison? [Non-Functional, Spec §FR-003]
- [ ] CHK017 Is the determinism assumption of the offline coordinator recorded? [Assumption, Spec §Assumptions]
- [ ] CHK018 Is it stated that no CLI/MCP surface or stored format changes? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
