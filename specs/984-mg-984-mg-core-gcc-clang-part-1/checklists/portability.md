# Portability Checklist: mg_core part 1 (MG-984)

**Purpose**: Requirements-quality review of the part 1 scan rules, allowlist, header map, pins and honesty statements
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Is the part 1 file set defined by exact directories, file kinds and exclusions? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the forbidden Windows headers, MSVC constructs and Microsoft CRT names enumerated? [Completeness, Spec §FR-002..§FR-004]
- [ ] CHK003 - Is every allowlisted platform-macro file named with the reason its uses are portable? [Completeness, Spec §FR-005, plan research.md]
- [ ] CHK004 - Is the header map's scope (which names are checked and which are deliberately left out) stated? [Completeness, Spec Clarifications]
- [ ] CHK005 - Are the pinned fixtures, output kinds and pin count named? [Completeness, Spec Clarifications, §SC-003]

## Requirement Clarity

- [ ] CHK006 - Is "include closure" defined, including how quoted and angle-bracket includes are treated? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK007 - Is the base revision the pins are taken from stated unambiguously? [Clarity, Spec §FR-010, plan Summary 3]
- [ ] CHK008 - Is a stale allowlist entry defined as a finding? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 - Is the "warning-clean" acceptance item of the plan reconciled with the unverified Linux build (recorded as unverified, not dropped)? [Consistency, Spec header, §SC-005]
- [ ] CHK010 - Are the planted-case counts consistent between FR-009 and SC-002 (6 rules caught plus 1 not reported)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Is Windows byte-identity measurable by both the pins and an include-only diff? [Measurability, Spec §SC-003, §SC-004]
- [ ] CHK012 - Is the test's pass condition stated as the conjunction of self-test, scan and pins? [Measurability, Spec §FR-009]

## Edge Cases and Dependencies

- [ ] CHK013 - Is the handling of sources merged later from G3 (MG-919) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the response to a pin mismatch on a non-Windows host specified (no Windows pin change)? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is a missing scanned directory defined as a failure rather than an empty pass? [Edge Case, Spec Clarifications]
- [ ] CHK016 - Is the inputs rule (dev fixtures only, no registered inputs, no holdout) stated for the pins? [Dependency, Spec Clarifications]

## Honesty

- [ ] CHK017 - Does the spec say the scan is a review aid that cannot prove a Linux build succeeds? [Honesty, Spec §Assumptions]
- [ ] CHK018 - Are the unverified items and the feature that first verifies them (MG-993) named? [Honesty, Spec header, §SC-005]
