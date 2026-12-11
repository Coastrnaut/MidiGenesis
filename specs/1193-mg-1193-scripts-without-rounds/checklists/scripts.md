# Scripts Requirements Quality Checklist: scripts/ without rounds

**Purpose**: Test the written requirements for pins, kept strings, the comment-only proof and holdout safety before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Requirement Completeness

- [ ] CHK001 Is the area given as an exact, countable file set? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the rule that makes a file "pinned" written so a reviewer can apply it to any file? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the files already known to be pinned or registered named? [Completeness, research R1]
- [ ] CHK004 Is every kind of kept line listed with its reason word and owner? [Completeness, Spec §FR-007, research R2]
- [ ] CHK005 Are the evidence files that prove the change written down by name? [Gap, data-model]

## Requirement Clarity

- [ ] CHK006 Is "comment-only change" defined in a way that can be checked without reading every line by hand? [Clarity, Spec §FR-005, contract]
- [ ] CHK007 Is "dev fixtures" tied to a findable list of tests or commands? [Clarity, Spec §FR-005, research R3]
- [ ] CHK008 Is "string that reaches an output" defined, with help text covered? [Clarity, Spec §FR-004]
- [ ] CHK009 Is the plan-id rule (drop beside an MG id, keep alone) stated once and the same in spec and research? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK010 Does the allocation's "60 files" agree with the measured area, or is the difference resolved? [Consistency, Clarifications]
- [ ] CHK011 Do the reason words in the spec (FR-007), research R2 and the data model match? [Consistency]
- [ ] CHK012 Is `theory_reference/` handled the same way in spec edge cases and research R1? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 Is SC-001 measurable from named capture files? [Measurability, Spec §SC-001]
- [ ] CHK014 Is SC-002 tied to a named check of blob hashes and the registration list? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is the case of a parsed-code difference (a real code change slipped in) covered with an outcome? [Exception Flow, Clarifications]
- [ ] CHK016 Is the case of the results checkout being absent covered? [Edge Case, Spec §FR-002]
- [ ] CHK017 Are JSON data files and `scripts/README.md` placed clearly in or out of the rewording? [Coverage, Spec §Edge Cases]

## Safety, Dependencies and Assumptions

- [ ] CHK018 Is it stated that no holdout path is read, listed or run, including during the pin search? [Safety, Spec §FR-009, FR-002]
- [ ] CHK019 Are predecessors (MG-1083, MG-1184, MG-1185, MG-1189) and later owners (MG-1165, MG-1187, MG-1195) named? [Dependency, Spec §Assumptions, FR-007]
