# Frame Budget Requirements Checklist: MG-544 Frame budget

**Purpose**: Unit tests for the requirements of the frame-budget measurement (targets, gestures, paths, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer).

## Requirement Completeness

- [x] CHK001 Is "visible-frame work" defined with explicit inclusions and exclusions (presentation, compositor)? [Completeness, Clarifications]
- [x] CHK002 Are all three gestures defined precisely enough to be repeated (frames, step sizes, zoom range, overlay content)? [Completeness, Clarifications]
- [x] CHK003 Are both paths and their availability conditions specified? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK004 Is every metadata field needed to interpret a frame time listed (incl. renderer, software flag, remote session, load)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is it unambiguous which statistic is compared with 16.7 ms and 33 ms (median of run p95)? [Clarity, Spec §FR-003]
- [x] CHK006 Is the mapping of targets to paths (primary vs fallback) stated without claiming more than this host? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 Are the 100k acceptance case and the 1M stress case treated consistently between spec, SC-003 and the summary requirement? [Consistency, Spec §SC-003]
- [x] CHK008 Is the percentile definition consistent with MG-430/MG-542 (nearest rank)? [Consistency, Plan]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-001..SC-004 be verified from the recorded report alone? [Measurability, Spec §SC]
- [x] CHK010 Is it explicit that a missed target is a reported result and not a hidden or failing test? [Clarity, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK011 Are no-OpenGL, software-OpenGL, loaded-host and whole-song-zoom cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the requirement that measured frames are the real frames (overlay present, identical commands on both paths) testable? [Coverage, Spec §FR-006]

## Non-Functional: privacy, network, regressions

- [x] CHK013 Is it stated that the benchmark is offline and changes no rendering default? [Non-functional, Spec §FR-007]
- [x] CHK014 Are reports required to be free of personal paths and identifiers? [Privacy, Gap]
- [x] CHK015 Is regression coverage of existing roll tests required? [Coverage, Spec §SC-004]

## Dependencies and Assumptions

- [x] CHK016 Are the owner blockers (no designated reference host, no hardware GPU in this session) recorded rather than assumed away? [Assumption, Clarifications]
- [x] CHK017 Is the dependency on MG-543 stress cases documented? [Dependency, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured misses are reported as measured per the spec's met/missed contract, not hidden
