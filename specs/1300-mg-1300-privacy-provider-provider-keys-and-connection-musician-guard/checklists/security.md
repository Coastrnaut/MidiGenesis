# Security and Privacy Requirements Quality Checklist: Provider key and connection guards

**Purpose**: Unit tests for the requirements of MG-1300 (key custody, no send before checks, consent separation, status honesty, redaction)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Key Custody

- [x] CHK001 - Is it specified that a storage failure commits nothing (no consent, no profile, no settings)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all places the key must never reach listed (settings, consent, profiles, any file)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the recovery offer bounded so it never includes saving the key elsewhere? [Clarity, Spec §Edge Cases]
- [x] CHK004 - Is the locked-keyring case covered as well as the unavailable one? [Coverage, Spec §Edge Cases]
- [x] CHK005 - Is the scope of the canary search defined (folder, recursion, raw bytes)? [Measurability, Spec §Clarifications]

## No Send Before Checks

- [x] CHK006 - Are the refused value classes defined precisely (prefix list, url rule)? [Clarity, Spec §Assumptions, Clarifications]
- [x] CHK007 - Is "zero calls" defined to include the model lookup? [Clarity, Spec §US2, SC-002]
- [x] CHK008 - Is it stated that Claude-shaped keys are not newly refused (no regression)? [Coverage, Spec §US2-4]
- [x] CHK009 - Is it stated that messages never repeat the pasted value? [Redaction, Spec §FR-003]

## Consent Separation and Status Honesty

- [x] CHK010 - Is the test-generation consent defined as separate from the connect consent? [Consistency, Spec §FR-006]
- [x] CHK011 - Is the initial plan-check state defined and its independence from the connection status stated? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK012 - Is "ambiguous listing" defined with measurable tie criteria and excluded models? [Clarity, Spec §FR-005, Edge Cases]
- [x] CHK013 - Is what the plan status may show bounded (reason code only, no plan or reply text)? [Privacy, Spec §Clarifications]

## Assumptions and Dependencies

- [x] CHK014 - Is the platform scope of the keyring mock stated? [Assumption, Spec §Assumptions]
- [x] CHK015 - Is it stated that mocks never count as real models in these checks? [Constitution, Gap]

## Notes

- CHK015 gap fixed: Assumptions now state that every provider in the checks is a scripted mock, never a real model. 15/15 met.
- Reviewed by the feature agent right after generation (lead brief).
