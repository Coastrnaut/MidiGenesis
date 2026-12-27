# Schema Requirements Checklist: bundle schema lineage query (MG-3927)

**Purpose**: Requirement quality for the shape fields, extra fields, invalid objects and unchanged outputs
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (the note names the section); it does not
mean implementation is complete.

## Requirement Completeness

- [x] CHK001 Are all four lineage query fields named with their types? [Completeness, Spec §FR-001] Met: FR-001 and data-model.md table. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK002 Is the treatment of extra fields stated? [Completeness, Spec §FR-002] Met: FR-002 (no other fields) and Edge Cases second bullet. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK003 Are the invalid objects that must match no shape named exactly? [Completeness, Spec §User Story 1 scenarios 2-3] Met: scenarios 2-3 ({"hello": 1}; write result without content_root). (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Clarity

- [x] CHK004 Is "matches exactly one shape" measurable per command? [Clarity, Spec §SC-001] Met: SC-001 (6 of 6, exactly one) and contracts/lineage-query-shape.md table. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK005 Is "a real output" defined (which commands, which input)? [Clarity, Spec §User Story 1 Independent Test, plan.md §Technical Context] Met: Independent Test (six commands on the committed lineage fixture run) and plan.md Technical Context. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Consistency

- [x] CHK006 Is forbidding extra fields consistent with what the command writes and with recorded outputs? [Consistency, Spec §Assumptions] Met: Assumptions (exactly four fields written; no recorded output found) and research.md first decision. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK007 Do the requirements leave the other five shapes unchanged, and is the compare shape's openness explained? [Consistency, Spec §FR-003, §Clarifications] Met: FR-003 and Clarifications Q2 (compare distinguished by its constants). (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Edge Case Coverage

- [x] CHK008 Are an empty chain and a null `missing` addressed? [Edge Case, Spec §Edge Cases] Met: Edge Cases first bullet. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK009 Is the depth of checking for chain items decided? [Edge Case, Spec §Clarifications] Met: Clarifications Q1 (chain items stay objects). (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Outputs and Checks

- [x] CHK010 Is it stated that no command output or recorded result changes? [Spec §FR-004, §SC-003] Met: FR-004 and SC-003. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK011 Is the check required to fail on schema keywords it does not understand? [Spec §FR-005] Met: FR-005 (fails on an unknown keyword). (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
