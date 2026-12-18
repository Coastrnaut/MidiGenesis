# Passage audition requirements checklist: MG-1287

**Purpose**: Unit tests for the requirements of the A/B passage audition (memory limit, report, privacy, planted case)
**Created**: 2026-12-18

`[x]` means the reviewer judged the requirement text satisfactory (CLAUDE.md: items reviewed before analyze and
implement); it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the passage defined precisely in bars and in frames (start and end, inclusive or not)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is every field of the report listed? [Completeness, Spec §FR-006, data-model.md]
- [x] CHK003 - Is the source of the memory limit and its default named? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the refusal codes and their messages specified? [Completeness, Spec §FR-004, §FR-005]

## Requirement Clarity

- [x] CHK005 - Are "peak memory" and "steady memory" defined so they can be checked? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is the limit comparison (strictly larger refused) unambiguous? [Clarity, Clarifications]
- [x] CHK007 - Is "auditioned" tied to an observable outcome (audio equal to the whole render's frames)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 - Do the scenarios, FRs and the contract use the same codes and fields? [Consistency, contracts/passage-audition.md]
- [x] CHK009 - Is the cache rule consistent with MG-518 (scopes never interchangeable)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK010 - Can every success criterion be measured by one automated test? [Measurability, Spec §SC-001..SC-005]
- [x] CHK011 - Is the planted failure (skipped step) stated with its expected outcome? [Acceptance, Spec §US1 scenario 4]
- [x] CHK012 - Is the test name given? [Traceability, Spec §Input]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are bad bar ranges, an end past the song and different tempo maps covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the "memory not known" case specified (never shown as zero)? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the repeat (reuse) scenario specified, and the no-cache case? [Coverage, Spec §US1 scenario 2, Clarifications]

## Non-Functional: Privacy and Offline

- [x] CHK016 - Is it stated that nothing leaves the computer and no network connection is made? [Privacy, Spec §FR-002]
- [x] CHK017 - Is it stated that the song and candidate are never written? [Integrity, Spec §FR-002]
- [x] CHK018 - Is the Qt-free core constraint stated? [Constitution, Spec §SC-005]

## Dependencies and Assumptions

- [x] CHK019 - Are the dependencies (MG-500 pair, MG-519 slice, MG-548 limit, MG-518 cache, platform seam) named? [Dependency, plan.md]
- [x] CHK020 - Is the scope boundary (no new window; playback by the existing transport; carried rows excluded) stated? [Scope, Clarifications, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
