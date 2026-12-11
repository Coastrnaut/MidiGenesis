# History Requirements Quality Checklist: One labelled history area

**Purpose**: Test the written requirements for the move rule, readers, frozen citations, the dangling check and the research coupling before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Requirement Completeness

- [x] CHK001 Is the move rule written so every one of the 685 files gets exactly one decision? [Completeness, Spec §FR-001, FR-002]
- [x] CHK002 Is the destination path of a moved file fully defined? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 Is the content of both READMEs (history and pointer) specified? [Completeness, Spec §FR-003, FR-006]
- [x] CHK004 Are the reader kinds and where readers are searched defined? [Completeness, Spec §Key Entities, research R2]
- [x] CHK005 Are the evidence files named? [Gap, data-model]

## Requirement Clarity

- [x] CHK006 Is "hash pin" defined precisely enough to separate it from a plain path citation? [Clarity, Spec §FR-002, research R1]
- [x] CHK007 Is "frozen citation" defined by location? [Clarity, Clarifications, FR-007]
- [x] CHK008 Is the planted dangling-reader test named and its pass condition stated? [Clarity, Spec §FR-007, SC-002]
- [x] CHK009 Is "same gated change" for research-path readers defined in terms a gate record can show? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK010 Does the move rule (path citations do not pin) agree with the allocation's "only where no hash pin or registration path exists"? [Consistency, Spec §FR-002, Input]
- [x] CHK011 Does the choice to diverge from RP-237's stricter rule appear with its reason? [Consistency, research R1]
- [x] CHK012 Do the handling of `autocreator.md` and the allocation's "dated plans" agree? [Consistency, Clarifications, Assumptions]

## Acceptance Criteria Quality

- [x] CHK013 Can SC-001 be measured from the move table and the base commit? [Measurability, Spec §SC-001]
- [x] CHK014 Can SC-003 be measured (which citations, which map)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 Is a reader inside the moved files themselves (one record citing another) covered? [Edge Case, Gap]
- [x] CHK016 Is the case of research's rename landing before or after the engineering move covered? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK017 Is a failure part-way through the move (some files moved, readers not yet repointed) prevented or recovered? [Recovery, Gap]

## Safety and Dependencies

- [x] CHK018 Is it stated that gated specs, `.autonomy/` and holdout paths are never edited, moved or read? [Safety, Spec §FR-005, FR-010]
- [x] CHK019 Are predecessors and coupled research items (MG-1184, MG-1186, MG-1053, MG-1006, MG-1191, MG-1194, RP-234, RP-237, RP-223) named? [Dependency, Spec §Assumptions, Input]

## Review notes (2026-12-11)

All 19 met after spec fixes: CHK003 README sections in FR-003; CHK005 evidence in FR-012; CHK006, CHK010 and CHK011
hash pin defined and the divergence from RP-237 stated in FR-002; CHK008 planted test named in FR-007; CHK009 same
gated change defined in FR-008; CHK014 SC-003 tied to a text search; CHK015 record-to-record citations covered;
CHK017 one-commit rule in FR-011. The rest were met as written.
