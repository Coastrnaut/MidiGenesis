# Build Checklist: MG-886 offline prose tempo reader

**Purpose**: Requirements quality for the prose tempo reader, grammar preservation, announcement and tests
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all accepted tempo forms listed explicitly, including case and separators? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the numeric range for a usable tempo stated with both bounds? [Completeness, Spec §FR-001]
- [x] CHK003 - Is "tempo-like phrase" defined so it can be decided for any text? [Completeness, Spec §Key Entities, §FR-002]
- [x] CHK004 - Is the exact warning text specified, including the phrase and the tempo the plan uses? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the surface that announces the warning named, and are other surfaces' behaviours stated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK006 - Is it clear when the prose is read at all (no structured tempo)? [Clarity, Spec §Edge Cases]
- [x] CHK007 - Is the treatment of decimals and numbers glued to letters defined? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Is it clear which of several tempo phrases wins and which are announced? [Clarity, Spec §Edge Cases, §FR-003]
- [x] CHK009 - Is "tempo N" followed by a unit defined as one phrase with one value? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 - Is the tempo range consistent with the existing brief range (20..300) everywhere it appears? [Consistency, Spec §FR-001..FR-003, §Assumptions]
- [x] CHK011 - Do the forms in User Story 1 match the forms in FR-001 and SC-001? [Consistency, Spec §US1, §FR-001, §SC-001]
- [x] CHK012 - Is the prose reader kept distinct from the prompt compiler grammar in trace, FR-004 and plan? [Consistency, Spec §Input, §FR-004]

## Acceptance Criteria Quality

- [x] CHK013 - Does each success criterion name a count or percentage that can be checked? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Does SC-004 name an anchored ctest line and an evidence location? [Measurability, Spec §SC-004]
- [x] CHK015 - Is "silent tempo default" tied to a field of the robustness report? [Measurability, Spec §FR-005, Plan §Design]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are the negative cases (no tempo-like phrase, `bpms`, `1990s`, bare `tempo`) covered with no warning? [Coverage, Spec §US2 scenario 2, §Edge Cases]
- [x] CHK017 - Is the historical-results scenario covered by named existing tests? [Coverage, Spec §US3, §Clarifications]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 - Are the Qt-free core placement and offline-only scope stated? [Constitution, Spec §Input, §Assumptions]
- [x] CHK019 - Is the no-silent-fallback rule applied (every ignored stated tempo is announced or read)? [Constitution, Spec §FR-002, §FR-003]
- [x] CHK020 - Are the dependencies (MG-716, MG-651, MG-652) and the robustness harness briefs named? [Dependency, Spec §Input]

## Notes

- Evaluated 2026-12-06 against spec, plan and contracts; CHK007 needed a spec fix (decimals and glued numbers added to
  Edge Cases) before it was ticked.
