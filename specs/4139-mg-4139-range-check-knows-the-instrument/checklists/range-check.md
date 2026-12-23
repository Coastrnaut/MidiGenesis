# Range Check Requirements Checklist: MG-4139

**Purpose**: Requirements quality for the range lookup order, the naming of the range used, the check version and what stays unchanged
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement-quality item met. Boxes are left open for a reader who did not
write the spec (lead rule 2026-12-22).

## Requirement Completeness

- [ ] CHK001 Is the full lookup order stated, from the tuned and opened cases to the role default? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Are all places that show the range used and the check version named? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is the set of range users that keep today's lookup listed? [Completeness, Spec §Clarifications, §Assumptions]

## Requirement Clarity

- [ ] CHK004 Are the possible range sources named with fixed words? [Clarity, Spec §FR-003]
- [ ] CHK005 Is "the version of the check" given a value and a starting point? [Clarity, Spec §FR-004, §Assumptions]
- [ ] CHK006 Is the cello's range given in notes and numbers? [Clarity, Spec §US1, §Assumptions]

## Requirement Consistency

- [ ] CHK007 Do FR-005 (lookup used to make notes unchanged) and the research ruling say the same? [Consistency, Spec §Input]
- [ ] CHK008 Does FR-006 (reason keeps today's form) agree with the new source being another role's program? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK009 Does each ledger AC map to a story and a counted success criterion? [Traceability, Spec §SC-001..004]
- [ ] CHK010 Is the committed-plan set of SC-004 named so it can be counted? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are a program in two roles, an uncatalogued program, drums and role exceptions covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is a passing song whose verdict could change named (another role's program)? [Coverage, Spec §Clarifications]

## Dependencies and Assumptions

- [ ] CHK013 Is the ruling that the CHART does not read this check stated as an assumption with its source? [Assumption, Spec §Assumptions]
- [ ] CHK014 Is the change to stored analysis outputs (a new block in every analysis) stated, with how old outputs are treated? [Gap, Spec §FR-004]
- [ ] CHK015 Does FR-004 name every place that gives a range verdict (analysis, compile line, export package, the four MCP tools, suggest), and is "added, none renamed or removed" stated? [Completeness, Spec §FR-004, §Clarifications]
- [ ] CHK016 Is the reading of a package without the version field (version 1) stated, and does the suggest refusal requirement say which track and note it names? [Clarity, Spec §FR-004, §US4]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
