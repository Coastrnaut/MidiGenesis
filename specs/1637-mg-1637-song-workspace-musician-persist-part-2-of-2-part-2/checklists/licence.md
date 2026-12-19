# Licence declaration requirements checklist: MG-1637

**Purpose**: requirements quality for saving and exporting reference licence declarations
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text to meet the item; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all five fields and their limits stated (lengths, address scheme, real date, no control characters)? [Spec §FR-001]
- [ ] CHK002 Is every carrier named that must keep the declaration (versions, project file, song text, archive, bundle)? [Spec §FR-004]
- [ ] CHK003 Is the refusal for each invalid field, the 65th declaration, a stale base and an assistant stated, with "nothing is stored"? [Spec §US2, §FR-002, §FR-003, §FR-007]
- [ ] CHK004 Is the command line's list and add behaviour specified, including text and JSON output and exit codes? [Spec §FR-005, contracts/reference-command.md]

## Requirement Clarity

- [ ] CHK005 Is "the person" defined for the command line versus the assistant tool server? [Spec §Clarifications]
- [ ] CHK006 Is "differs only by the added declaration" clear about locks and plan state being unchanged? [Spec §FR-002, §US2-4, plan]
- [ ] CHK007 Is "a real calendar date" unambiguous (format and leap years)? [Spec §FR-001, research.md]

## Requirement Consistency

- [ ] CHK008 Do the spec's SC-001 places and the quickstart's checked places agree (archive by construction)? [Spec §SC-001, quickstart.md]
- [ ] CHK009 Do the error codes in the contract match research.md and the data model? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 Is SC-002 (0 versions stored by refusals) countable from the version history? [Spec §SC-002]
- [ ] CHK011 Is SC-003 (exports without declarations unchanged) stated as byte identity with a defined comparison? [Spec §SC-003, §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are the no-declarations, duplicate reference and damaged stored value cases covered? [Spec §Edge Cases]
- [ ] CHK013 Is the later note edit keeping the declarations covered? [Spec §US1-4]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK014 Is the offline rule (the address is never fetched or checked online) stated? [Spec §Assumptions]
- [ ] CHK015 Are dependencies (workspace service, archive, provenance metadata) and the out-of-scope removal recorded? [Spec §Dependencies, §Assumptions]
