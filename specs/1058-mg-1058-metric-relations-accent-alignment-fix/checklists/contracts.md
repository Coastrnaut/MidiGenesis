# Contract Quality Checklist: Metric relations accent_alignment fix and declaration check

**Purpose**: Unit tests for the MG-1058 requirements (corrected relation, fixtures, card text, zero-weight targets,
E41 timing)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

Depth: standard. Audience: reviewer before implement.

## Requirement Completeness

- [ ] CHK001 Are the hand values for every fixture written in the spec with their research source? [Completeness, Spec §US1, §SC-001]
- [ ] CHK002 Are the failure modes the card must state listed explicitly? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the set of weight profiles covered by the zero-weight refusal (genre and preset) stated? [Completeness, Spec §FR-004, Gap]
- [ ] CHK004 Is the owner of the E41 deviation note stated? [Completeness, Spec §FR-005, §Clarifications]

## Requirement Clarity

- [ ] CHK005 Is "does not move away from 0.5" stated as a measurable inequality? [Clarity, Spec §FR-001]
- [ ] CHK006 Is the 17.8 gap threshold explained from the formula and tolerance? [Clarity, Spec §US1]
- [ ] CHK007 Is the timing condition for implementation unambiguous (who reports, what event)? [Clarity, Spec §FR-005]

## Consistency and Acceptance

- [ ] CHK008 Does the no-other-change rule agree with the regenerated documents and the profile target removal? [Consistency, Spec §FR-004, §FR-006]
- [ ] CHK009 Does REV-12 item 4 / fold row 46 map to stories and success criteria? [Traceability, Spec §SC-001..SC-004]
- [ ] CHK010 Are the tests and logs showing each success criterion named? [Measurability, Gap]

## Dependencies

- [ ] CHK011 Is the frozen-table sha256 dependency on the E41 entry and RC1 report handling documented? [Dependency, Spec §FR-005]
- [ ] CHK012 Are the other rows using the old reason key addressed? [Coverage, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
