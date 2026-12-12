# File-Name Safety Requirements Checklist: MG-1093b

**Purpose**: Unit tests for the requirements of the shared file-name rule (device names, UTF-8 cut, containment,
user-visible changes) before planning is implemented
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met (autonomous lead review, 2026-12-10); it does
not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the complete device-name set listed, including COM0/LPT0, the superscript forms and CONIN$/CONOUT$? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the comparison rule (base before the first dot, trailing spaces removed, ASCII case ignored) stated once and used by both rules? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the export-side actions for each changed form (prefix, cut, byte replacement) specified? [Completeness, Spec §FR-002, FR-004, FR-005]
- [x] CHK004 - Is the import-side refusal (code and message) specified for the newly refused names? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the containment answer for dangling links specified, including chains and a bound on chain length? [Completeness, Spec §FR-007]
- [x] CHK006 - Are all user-visible behaviour changes listed with before and after values? [Completeness, Spec §User-visible changes]

## Requirement Clarity

- [x] CHK007 - Is the cut point defined in bytes and characters without ambiguity (last whole character within 100 bytes, then re-trim)? [Clarity, Spec §FR-004]
- [x] CHK008 - Is the maximum export name length stated consistently with the `_` prefix of a device name? [Clarity, Spec §Key Entities]
- [x] CHK009 - Is "superscript digit" defined by its exact byte form? [Clarity, Spec §Assumptions]
- [x] CHK010 - Is it explicit that a dangling link pointing inside is still judged outside? [Clarity, Spec §Clarifications, FR-007]

## Requirement Consistency

- [x] CHK011 - Do the export and import rules use the same device-name definition with no second list? [Consistency, Spec §FR-001..FR-003]
- [x] CHK012 - Is FR-009 (unchanged names) consistent with the user-visible change list (no unlisted change)? [Consistency, Spec §FR-009]
- [x] CHK013 - Is the campaign-id consequence of the export rule listed as a change rather than left implicit? [Consistency, Spec §User-visible changes]

## Acceptance Criteria Quality

- [x] CHK014 - Is the round-trip guarantee measurable over a named input set with a minimum size? [Measurability, Spec §FR-006, SC-001]
- [x] CHK015 - Are the MG-1093 findings tied to a measurable target (0 findings for 1-4)? [Measurability, Spec §SC-004]
- [x] CHK016 - Is "names unchanged otherwise" measurable through existing tests without expectation changes? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are empty names, `CLOCK$`, mixed case, multiple spaces before an extension, DEL and invalid UTF-8 covered? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is the case of a link that cannot be created (no rights) addressed? [Coverage, Spec §Assumptions]
- [x] CHK019 - Are paths without dangling links stated to keep their containment answers? [Coverage, Spec §FR-008]

## Non-Functional, Dependencies and Assumptions

- [x] CHK020 - Is the Qt-free core constraint for the shared rule stated? [Constraint, Spec §Assumptions]
- [x] CHK021 - Are the predecessor (MG-1093) and its findings file named as the source of the inputs? [Dependency, Spec §Input]
- [x] CHK022 - Are the unchanged limits (100-byte export, 240-byte import) recorded as assumptions? [Assumption, Spec §Assumptions]

## Notes

- Evaluation 2026-12-10: CHK005 failed first (no chain-length bound in the spec; the plan had 40) and CHK008 failed first
  (Key Entities said "at most 100 bytes" while the `_` prefix gives 101); both were fixed in spec.md before ticking.
- `/speckit-implement` reads this checklist's state and does not change its markers.
