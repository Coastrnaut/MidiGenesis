# Security and Platform-Seam Requirements Checklist: MG-989

**Purpose**: Unit tests for the requirements of the Linux credential store and transcript-cipher seam
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met, not that code is done.

## Requirement Completeness

- [x] CHK001 - Are the refusal outcomes defined for every keyring state (unavailable, locked, failed, not found)? [Completeness, Spec §FR-005, §FR-006]
- [x] CHK002 - Is the item identity (attributes and label) used in the keyring specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the transcript and audit behaviours on Linux both specified, including that plain audits keep working? [Completeness, Spec §FR-009, §FR-010]
- [x] CHK004 - Are all call sites that must move to the seam identified (studio and service layer)? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 - Is "clear message" made concrete by naming the error codes and the facts each message states? [Clarity, Spec §FR-005, Story 3]
- [x] CHK006 - Is the timeout bound quantified? [Clarity, Spec §FR-008, §SC-005]
- [x] CHK007 - Is "never plaintext" stated as a testable condition (which folders are scanned, which bytes)? [Clarity, Spec §FR-007, Story 3 scenario 3]

## Requirement Consistency

- [x] CHK008 - Do the validation error codes on Linux match the Windows codes? [Consistency, Spec §FR-004, Story 2]
- [x] CHK009 - Are the Clarifications consistent with FR-006 (no prompt) and FR-009 (refusing cipher)? [Consistency, Spec §Clarifications]
- [x] CHK010 - Is the Windows byte-identity requirement consistent across stories, FRs and success criteria? [Consistency, Spec §FR-002, §SC-001]

## Acceptance Criteria Quality

- [x] CHK011 - Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §User Scenarios]
- [x] CHK012 - Are the named tests mapped to the FRs they cover? [Traceability, Spec §FR-012]
- [x] CHK013 - Is the skip condition for the real keyring case defined with a named reason? [Measurability, Spec §FR-012, §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are the no-default-collection, timeout, duplicate-item and invalid-stored-value cases covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the development environment override's behaviour on Linux specified? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is the provider behaviour after a refused or missing credential (no silent switch, offline default) stated? [Coverage, Spec §FR-011]

## Non-Functional (Security and Privacy)

- [x] CHK017 - Is redaction of keyring error detail required? [Security, Spec §Edge Cases]
- [x] CHK018 - Is network use excluded for the keyring path? [Security, Spec §FR-008]
- [x] CHK019 - Are mock-only keys in tests required? [Privacy, Spec §Assumptions]
- [x] CHK020 - Is the Qt-free core constraint stated? [Constraint, Spec §FR-013]

## Dependencies and Assumptions

- [x] CHK021 - Are the predecessor (MG-986) and the Linux build dependency (L1) stated with what this feature does before they land? [Dependency, Spec §Assumptions]
- [x] CHK022 - Are the out-of-scope follow-ups (Linux transcript encryption, CLI key ring, UI wording) recorded? [Assumption, Plan §Out of scope]

## Notes

- Review 2026-12-07 (group agent): 22/22 met after adding the MG-986 independence note and the CLI key ring and
  UI wording follow-ups to the spec Assumptions (CHK021, CHK022).
- `/speckit-implement` reads checklist state but does not modify markers.
