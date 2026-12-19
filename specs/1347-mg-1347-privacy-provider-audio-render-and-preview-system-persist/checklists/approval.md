# Approval Guard Requirements Checklist: A SoundFont approval follows the file's content

**Purpose**: Unit tests for the requirements of MG-1347 (licence-approval guard, determinism, planted failure, no implicit
writes, no network)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all the file properties that must match before a remembered fingerprint is reused listed explicitly? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the behaviour after a swap (code, backend used, announcement, what is never loaded) fully specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is it stated that the approval manifest is never written by the revocation? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is restoring the approved content (approval valid again) covered by a scenario? [Coverage, Spec §US1-3]

## Requirement Clarity

- [ ] CHK005 - Is the safety window quantified with a figure and its reason? [Clarity, Spec §FR-001]
- [ ] CHK006 - Is "stable over 50 runs" defined precisely (inside one run or across runs)? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "not re-read" given an observable measure? [Measurability, Spec §SC-003]

## Requirement Consistency

- [ ] CHK008 - Are FR-001 and the Assumptions' residual limit consistent (no requirement promises more than the rule delivers)? [Consistency, Spec §FR-001, §Assumptions]
- [ ] CHK009 - Do the success criteria SC-001..003 map one to one onto the acceptance scenarios and requirements? [Traceability]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are the missing-file and read-during-swap cases addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Is the planted failure (content check skipped) defined so the check can detect it? [Coverage, Spec §FR-006, §SC-002]

## Non-Functional, Privacy and Dependencies

- [ ] CHK012 - Is it stated that the check sends nothing over the network and uses synthetic files and the fake library only? [Privacy, Spec §FR-005, §Assumptions]
- [ ] CHK013 - Is the threat model (accidental swap and timestamp-preserving copy, not a hostile local user) documented? [Assumption, Spec §Assumptions]
- [ ] CHK014 - Is the fallback announced rather than silent (no silent fallback rule)? [Privacy, Spec §FR-003]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
