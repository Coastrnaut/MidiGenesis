# Network Guard Requirements Checklist: Redirect targets and relay hosts are judged by the allowlist

**Purpose**: Unit tests for the requirements of MG-1358 (every host judged, relay refusal scope, refusal text privacy, no
follow or resend, mock-only check, planted first-host guard)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is it stated that every host involved (configured endpoint and each redirect target) is judged? [Completeness, Spec §FR-005]
- [ ] CHK002 - Is the content of the refusal (target host and its decision code) specified? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 - Is the relay refusal's scope (every network mode, before the allowlist) stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 - Is "relay host" defined by a named list and a matching rule (whole name labels)? [Clarity, Spec §FR-004, §Key Entities]
- [ ] CHK005 - Are the redirect statuses covered listed explicitly? [Clarity, Spec §US1-1, §SC-001]

## Requirement Consistency

- [ ] CHK006 - Is "judge the target" consistent with "never follow" (an allowed target is still refused)? [Consistency, Spec §FR-001, §US1-3]
- [ ] CHK007 - Is the treatment of an already saved relay entry consistent with "no silent edit of settings"? [Consistency, Spec §Clarifications, §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK008 - Are a missing, relative and invalid redirect target addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 - Are look-alike names (no dot boundary) and spelling variants (case, trailing dot, subdomain) addressed? [Edge Case, Spec §US2-2, §US2-3]
- [ ] CHK010 - Is the planted first-host-only guard defined so the check detects it? [Coverage, Spec §US1-4, §SC-003]

## Privacy and Dependencies

- [ ] CHK011 - Is it stated that the refusal text carries no credentials or request body? [Privacy, Spec §FR-003]
- [ ] CHK012 - Is it stated that the redirect target is never contacted and no automatic resend happens? [Privacy, Spec §US1-1, §Edge Cases]
- [ ] CHK013 - Is the check limited to fake servers on 127.0.0.1 and names that are never resolved? [Privacy, Spec §FR-006]
- [ ] CHK014 - Is the dependency on the MG-660 list and its ownership documented? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
