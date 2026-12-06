# Fixture and Versioning Requirements Checklist: MG-882

**Purpose**: Requirements-quality review of the label fixes, amendment A1 and the freeze
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; it does not mean the work is done. `/speckit-implement`
reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are all 21 (passage, rule) pairs named, with the rule each fix changes? [Completeness, Spec §US1, §US2, §FR-003]
- [x] CHK002 - Is the content of each corrected finding (voices, tick, severity) specified or traceable to a named source? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 - Is the required content of the amendment (base sha256, reading, relabel list, recheck request) defined? [Completeness, Spec §FR-001, §FR-008]
- [x] CHK004 - Are the protocol updates (change log, B1/B2 dispositions, frozen hashes) required explicitly? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "no internal contradiction" of V6 defined so that it can be judged (one verdict per crossing passage)? [Clarity, Spec §SC-003]
- [x] CHK006 - Is it unambiguous which file is frozen and which new file carries the amendment? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK007 - Is the severity rule for the corrected tendency-tone findings stated (info on a pop melody, warning otherwise)? [Clarity, Spec §US2]

## Requirement Consistency

- [x] CHK008 - Is the amendment approach consistent with the version 2 file's own rule "a later change is a version 3 file"? [Consistency, Spec §Assumptions, Clarifications]
- [x] CHK009 - Are the label `definitions_sha256` requirements consistent with "A1 changes no rule"? [Consistency, Spec §FR-002, Key Entities]
- [x] CHK010 - Do the counts agree across stories and success criteria (6 + 15 passages = 21 files; 18 + 1 tendency findings)? [Consistency, Spec §US2, §SC-002]

## Acceptance Criteria Quality

- [x] CHK011 - Is the pass condition measurable (0 mismatches, 0 excluded defects, named anchored ctest line)? [Measurability, Spec §SC-001, §SC-004]
- [x] CHK012 - Is byte-identity of untouched files stated with exact scope (137 labels, 158 notes, all version 1 files)? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is the stale-entry behaviour (a defect that agrees with its label) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the open inner-voice question recorded with the passages it concerns and where it goes? [Edge Case, Spec §Edge Cases, §FR-008]
- [x] CHK015 - Is a tampered amendment (sha256 differs from the manifest) covered by a requirement? [Coverage, Spec §FR-004]

## Dependencies and Assumptions

- [x] CHK016 - Is the research recheck dependency stated with what stays open when this feature reports? [Dependency, Spec §FR-008, Clarifications]
- [x] CHK017 - Are out-of-scope items (MG-877 product checkers, reference code, frozen theory C++ files) stated? [Assumption, Spec §Assumptions, §FR-005]
- [x] CHK018 - Is the holdout exclusion stated? [Assumption, Spec §Edge Cases]

## Notes

- Evaluated 2026-12-06 by the feature agent. Fixed before ticking: CHK001/CHK002 (spec named only some passages; added
  the "Label fixes" table), CHK010 (spec said 18 leading-tone findings; the B2 row's 18 is 17 leading tone + 1
  seventh), CHK005 (SC-003 made judgeable). All 18 items met after the fixes.
