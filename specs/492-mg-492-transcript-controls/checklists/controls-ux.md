# Transcript controls requirements quality checklist: MG-492

**Purpose**: Reviewer-owned unit tests for the MG-492 requirements (keyboard/accessibility, deletion safety, privacy text, writer path, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are all controls (keep, retention, apply, list, three delete actions, info, status) enumerated? [Completeness, Spec §FR-001..FR-003, contract]
- [x] CHK002 - Is the content of the explanation text fully specified (encryption, portability, export exclusion, residual copies, what deletion keeps)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are empty, error and read-only states defined? [Completeness, Spec Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is the portability statement precise enough to avoid overclaiming (roaming-profile exception)? [Clarity, research R1]
- [x] CHK005 - Is the initial retention value defined when keeping is first enabled? [Clarity, Clarifications]
- [x] CHK006 - Is the confirmation default (safe choice) stated? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 - Is "deletion keeps music, history, candidates and audit" consistent with MG-491 FR-009 and MG-490 append-only audit? [Consistency, Spec §FR-007]
- [x] CHK008 - Is the export exclusion rule consistent with autocreator section 5 (archive excludes raw transcripts by default)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-001 (100% of versions, candidates, audit rows and music remain) be measured by counts before and after? [Measurability, Spec SC-001]
- [x] CHK010 - Can "no decryption by the controls" be measured? [Measurability, Spec SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are declined confirmations and partially expired sets covered? [Coverage, Spec US2]
- [x] CHK012 - Is the behaviour when no workspace is open in the studio defined? [Gap, plan]

## Non-Functional: accessibility, privacy, architecture

- [x] CHK013 - Are accessible names, keyboard reachability and mnemonics required for every interactive control? [Accessibility, Spec §FR-006]
- [x] CHK014 - Is it required that the dialog never shows transcript text? [Privacy, Spec Edge Cases]
- [x] CHK015 - Is the writer-path requirement (no database access from the interface) stated as testable? [Architecture, Spec §FR-004]

## Dependencies and Evidence

- [x] CHK016 - Are dependencies on MG-491, MG-490, MG-324 and the future MG-353 export documented? [Dependency, Assumptions]
- [x] CHK017 - Is it stated that tests are automated offscreen checks, not user research or a screen-reader walkthrough? [Assumption, Gap]

## Notes

- Generated for reviewer use; left unchecked by the agent.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; transactional reservation, append-only audit, DPAPI ciphertext-only transcripts, port-only dialog and pause-not-switch failover cross-checked against tests.
