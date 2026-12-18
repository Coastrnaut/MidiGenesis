# Export Record Checklist: Export assistant audio previews record their SoundFont and licence

**Purpose**: Unit tests for the requirements of MG-3701 (plan listing, oscillator byte-identity, record content and pairing, failure paths)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is it specified where each record appears in the plan relative to its preview? [Completeness, Spec §FR-001]
- [x] CHK002 - Is it specified that records take part in the existing-file marking, replace confirmation and changed-target check? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the record's contents defined by reference to one contract rather than restated differently? [Completeness, Spec §FR-003, Key Entities]
- [x] CHK004 - Is it specified that written and replaced lists include records? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the condition for planning a record (previews selected AND SoundFont source) stated with both parts? [Completeness, Spec §FR-001, US2/AS2]

## Requirement Clarity

- [x] CHK006 - Is the record file name rule given with an example path? [Clarity, Spec §Assumptions]
- [x] CHK007 - Is "renderer name" defined per preview (song versus soloed track)? [Clarity, Spec §Assumptions]
- [x] CHK008 - Is "byte-identical" bounded to the plan and every written byte for oscillator or no-preview exports? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Do the dialog's plan and the run's plan have to agree, and is the consequence of disagreement stated? [Consistency, Spec §FR-006, Edge Cases]
- [x] CHK010 - Is the new plan kind consistent between Clarifications and Key Entities (own kind, never counted as a preview)? [Consistency, Spec §Clarifications, Key Entities]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 be measured with a count N of previews and N records? [Measurability, Spec §SC-001]
- [x] CHK012 - Is the mismatch outcome named by its diagnostic code? [Measurability, Spec §FR-007, SC-003]

## Scenario & Edge Case Coverage

- [x] CHK013 - Is the render-failure path defined (no record for unwritten previews)? [Coverage, Spec §FR-005]
- [x] CHK014 - Is a record write failure defined with its error code? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are left-over records from an earlier SoundFont export addressed? [Edge Case, Spec §Clarifications]
- [x] CHK016 - Is the unknown-licence case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are excluded muted tracks addressed for records? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK018 - Is it stated that a record carries no folder path or time stamp (privacy and reproducibility)? [Gap, Spec §FR-003]
- [x] CHK019 - Is the Qt-free core constraint stated? [Constraint, Spec §Assumptions]

## Dependencies & Assumptions

- [x] CHK020 - Is the dependency on MG-3522's record and check named, with the check itself unchanged? [Dependency, Spec §FR-007, Ledger line]
- [x] CHK021 - Is the out-of-scope list (listen packet, blind sets, MG-1247, MG-2925) recorded? [Scope, Spec §Assumptions]
