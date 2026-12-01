# Payload Inspector Requirements Checklist: MG-487

**Purpose**: Unit tests for the requirements of the payload preview, the digest binding and the inspector (reviewer gate)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the lead judged the requirement-quality criterion satisfied. Defaults (no interactive answers): standard depth, PR reviewer, with the focus on exact binding and secrecy.

## Requirement Completeness

- [ ] CHK001 Are all elements the preview must show enumerated (destination, provider, model, policy decision, retention, headers, body, redaction report, digest)? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all failure codes for binding and approval listed, with "nothing sent" stated? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK003 Is the persisted studio preference (name, default) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 Is "exact payload" defined as the body bytes after redaction, plus the destination URL, excluding the credential header? [Clarity, Clarifications Q1]
- [ ] CHK005 Is the lifetime of an approval (single use, in process, not persisted) unambiguous? [Clarity, Clarifications Q2]
- [ ] CHK006 Is "no secrets visible" defined by an explicit list of secret kinds? [Clarity, Clarifications Q4]

## Requirement Consistency

- [ ] CHK007 Is the preview required to use the same configuration and redaction policy as the send path (no separate assembly)? [Consistency, Spec §FR-001]
- [ ] CHK008 Is the binding consistent with account failover (key changes allowed) and budget retries (refused)? [Consistency, Spec §Edge Cases]
- [ ] CHK009 Are the sharing toggles consistent with the existing MG-179/MG-292 settings? [Consistency, Spec §US3]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are mismatch, missing approval, reuse and policy-refused cases each covered by an acceptance scenario? [Coverage, Spec §US2]
- [ ] CHK011 Is the streaming body variant covered? [Edge Case, Spec §US1]
- [ ] CHK012 Is Cancel defined to leave no armed approval? [Edge Case, Spec §US3]

## Non-Functional

- [ ] CHK013 Is it required that building a preview performs no I/O and reads no credential? [Security, Spec §NFR-001]
- [ ] CHK014 Are keyboard operation and accessible names required for every inspector control? [Accessibility, Spec §FR-008]
- [ ] CHK015 Is backward compatibility without an approval object stated? [Regression, Spec §NFR-002]
- [ ] CHK016 Is the evidence restricted to loopback fakes with no real provider? [Evidence, Spec §Input]

## Dependencies and Assumptions

- [ ] CHK017 Is the digest algorithm, with its limitation (it detects change but does not authenticate), documented? [Assumption, Spec §Assumptions]
- [ ] CHK018 Is the deferral of composing-path adoption to MG-447+ recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
