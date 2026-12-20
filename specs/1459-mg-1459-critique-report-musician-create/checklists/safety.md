# Safety Requirements Quality Checklist: local:qwen critic (MG-1459)

**Purpose**: Unit tests for the requirements on consent, no fallback, no resend and refusal exit codes
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the consent condition (which grant, which server, which model, which consent text) stated before any connection? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is the refusal for a missing grant named with its code and exit number? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is every refusal outcome (no consent, not loopback, no host network code, unreachable, failure after sending) given a code and exit number? [Completeness, Spec §FR-003..FR-009]
- [ ] CHK004 - Is it stated whether anything is recorded on each failure outcome? [Completeness, Spec §FR-006, FR-009]
- [ ] CHK005 - Is the provenance content of a successful local critique specified (class, remote, mock, cost, endpoint, model, sent)? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK006 - Is "unreachable" defined precisely enough to tell it apart from a failure after sending? [Clarity, Spec §Assumptions, FR-006]
- [ ] CHK007 - Is "loopback" defined by the exact host names accepted? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is the number of connection attempts bounded explicitly (no probe, one request)? [Clarity, Spec §FR-005, Clarifications]

## Requirement Consistency

- [ ] CHK009 - Are the exit codes consistent with the existing `critique s5a` refusals for the same conditions? [Consistency, Spec §FR-004, FR-007]
- [ ] CHK010 - Is the behaviour of the unchanged paths (offline, mock, replay, other local names, cloud) stated so the new option does not alter them? [Consistency, Spec §FR-010, Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is the no-remote-fallback rule stated for the unreachable case, including when a cloud key variable is set? [Coverage, Spec §US2 scenario 4]
- [ ] CHK012 - Are redirect and dry-run behaviours specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is the case of a commentary claiming listening covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK014 - Are the success criteria countable (requests made, critiques recorded, connections made)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK015 - Does the spec name the acceptance test and say its server is a planted stand-in, never a real model? [Traceability, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
