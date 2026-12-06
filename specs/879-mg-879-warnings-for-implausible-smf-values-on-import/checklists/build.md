# Requirements Quality Checklist: MG-879 SMF plausibility warnings (build review)

**Purpose**: Unit tests for the MG-879 requirements before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all four implausible value kinds named with a diagnostic code each? [Completeness, Spec §FR-001]
- [ ] CHK002 Is every threshold stated as a number with inclusive or exclusive bounds? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all output surfaces that show the warnings listed? [Completeness, Spec §FR-004]
- [ ] CHK004 Is the place where the thresholds are documented for users named? [Completeness, Spec §FR-002, Plan]

## Requirement Clarity

- [ ] CHK005 Is the exact warning line form specified, including the no-track case? [Clarity, Clarifications]
- [ ] CHK006 Is "song length" defined with its unit and how it is measured? [Clarity, Clarifications]
- [ ] CHK007 Is the reported "value" defined per code (units, the value used instead)? [Clarity, Spec US1, data-model]
- [ ] CHK008 Is track numbering (0- or 1-based) in the text form stated? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK009 Do the thresholds agree between FR-002, SC-003, the data model and the research decisions? [Consistency]
- [ ] CHK010 Does "no change to imported content" (FR-003) agree with the edge case on existing clamping? [Consistency, Edge Cases]
- [ ] CHK011 Does the zero-tempo edge case avoid double reporting with the existing `import.bad_tempo`? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Is "exactly one warning per planted file" measurable with named planted files? [Measurability, Spec §SC-001]
- [ ] CHK013 Is the fixture set for "plausible files give none" defined so it can be enumerated? [Measurability, Spec §SC-002]
- [ ] CHK014 Does SC-004 name an anchored ctest line covering both stories' independent tests? [Traceability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are boundary values on both sides of every threshold covered? [Edge Case, Spec §SC-003, US2]
- [ ] CHK016 Is the case of several implausible values in one file covered? [Edge Case]
- [ ] CHK017 Is the JSON form of each surface covered as well as the text form? [Coverage, Spec §FR-004]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK018 Is the Qt-free placement of the checks stated? [Constitution, Spec §FR-001]
- [ ] CHK019 Is the MCP part of the entry's acceptance addressed with a recorded, reversible decision? [Assumption, Spec Assumptions]
- [ ] CHK020 Is the studio surface identified concretely? [Assumption, Spec Assumptions]
- [ ] CHK021 Is the evidence log location named? [Spec §SC-004]
