# Glossary Requirements Checklist: Studio words with glossary tooltips (MG-1707)

**Purpose**: Unit tests for the requirements of the studio glossary, its guide section and the label tooltips
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is every covered label named (which tabs and which button)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is each word's definition written down in one place that the plan points to? [Completeness, Contract]
- [ ] CHK003 - Is the guide section's name and place stated? [Completeness, Spec §FR-003, Research R1]
- [ ] CHK004 - Is the treatment of a word without a label (Simple) stated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "the tooltip shows the definition" made exact (begins with the definition, hint after)? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is the exact line form of a guide entry fixed so two readers would write it the same way? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is "one-sentence plain definition" testable (one sentence, full stop, no line break)? [Clarity, Data model]

## Requirement Consistency

- [ ] CHK008 - Do FR-002, the clarification on Simple and the contract table list the same eight words? [Consistency]
- [ ] CHK009 - Is keeping the existing shortcut hints consistent with the tooltip rule? [Consistency, Spec §FR-004, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001 and SC-002 counts (0 differences) objectively measurable? [Measurability, Spec §SC-001, SC-002]
- [ ] CHK011 - Is the acceptance test named with its ledger name? [Traceability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is the drift case (guide or tooltip changed alone) covered by a scenario? [Coverage, Spec §US1 scenario 3]
- [ ] CHK013 - Are words outside the glossary excluded from the guide list and tooltips rule? [Coverage, Spec §FR-005]

## Dependencies and Assumptions

- [ ] CHK014 - Is the docs file limit (40 tracked docs files) respected by the chosen place? [Assumption, Plan]
- [ ] CHK015 - Are existing docs checks that read the guide named as constraints? [Dependency, Plan §Technical Context]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
