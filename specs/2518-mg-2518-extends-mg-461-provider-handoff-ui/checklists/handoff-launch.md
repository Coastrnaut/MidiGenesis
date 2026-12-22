# Handoff Launch Requirements Quality Checklist: MG-2518

**Purpose**: Unit tests for the requirements of the handoff launch step, approval record and first-result provenance (preservation, route, consent, stale route, provenance, old route, privacy, test planting, traceability)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Completed-Task Preservation

- [x] CHK001 Are all task states the launch step refuses listed (done, running, waiting for review, unresolved request or loop turn)? [Completeness, Spec §FR-002]
- [x] CHK002 Is it required that a refusal sends nothing and creates no request? [Clarity, Spec §FR-002]
- [x] CHK003 Is the launch step required as the one path for every session continuation, with the studio wiring named as a split? [Completeness, Spec §FR-001, §Clarifications]

## Route Resolution

- [x] CHK004 Is the route source defined as the current assignment only? [Clarity, Spec §FR-003]
- [x] CHK005 Is the outcome for an unresolvable route defined, with no fallback and no switch? [Completeness, Spec §FR-003, §Edge Cases]
- [x] CHK006 Is the offline route's behaviour (no provider, no consent) specified? [Coverage, Spec §Edge Cases]

## Consent

- [x] CHK007 Is consent required to be rechecked before the first call on a provider route, including after withdrawal? [Completeness, Spec §FR-004, §Edge Cases]

## Approval and Stale Route

- [x] CHK008 Are all fields of the approval record listed, including how partial applies are recorded? [Completeness, Spec §FR-005, §Edge Cases]
- [x] CHK009 Is the scope fingerprint defined precisely (what it covers and excludes)? [Clarity, Spec §Clarifications, §FR-005]
- [x] CHK010 Is "stale route" defined in checkable terms (version and profile against the approval)? [Clarity, Spec §FR-008]
- [x] CHK011 Is the behaviour defined both with a named approval and without one? [Coverage, Spec §FR-008, §Clarifications]
- [x] CHK012 Is the case of two handoffs of the same task specified? [Edge Case, Spec §Edge Cases]

## Provenance

- [x] CHK013 Are the provenance fields of a handed-off result listed (profile, model, approval id, version, fingerprint)? [Completeness, Spec §FR-006]
- [x] CHK014 Is exclusion of the previous profile from result provenance stated, and consistent with the approval keeping it as history? [Consistency, Spec §FR-007, §Clarifications]
- [x] CHK015 Is it stated that the provenance names only the route actually used? [Clarity, Spec §FR-007]

## Old Route and Compatibility

- [x] CHK016 Is behaviour for tasks without any approval (creation assignment, older workspaces) defined byte for byte? [Coverage, Spec §FR-009, §SC-004]
- [x] CHK017 Are the existing MG-461 tests required to pass unchanged? [Coverage, Spec §FR-009]

## Privacy and Honesty

- [x] CHK018 Is it required that neither record holds prompts, responses, credentials, e-mail or paths, with the context referenced by fingerprint? [Non-Functional, Spec §FR-010]
- [x] CHK019 Are mock results required to stay labelled mock? [Non-Functional, Spec §Edge Cases]

## Acceptance Criteria and Test Planting

- [x] CHK020 Are the success criteria numeric and checkable (0 sends, 100% of runs, 0 occurrences)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK021 Is a planted case with the MG-461 behaviour required for each AC, and is its failure meaningful (real send counts)? [Traceability, Spec §FR-011, Story 1 scenario 5, Story 2 scenario 6]
- [x] CHK022 Are tests limited to scripted providers and planted workspaces (zero outbound, 0 USD)? [Measurability, Spec §FR-011]

## Scope and Traceability

- [x] CHK023 Does each AC map to stories, FRs, SCs and a named test? [Traceability, Spec §Traceability]
- [x] CHK024 Is the read-only CLI read-out specified, including that it sends and changes nothing? [Completeness, Spec §FR-012]
- [x] CHK025 Are the budget-exhausted-between-handoff-and-launch case and its refusal specified? [Edge Case, Spec §Edge Cases]
- [x] CHK026 Are dependencies (MG-461, MG-494, MG-360, MG-363, MG-486, MG-485) and the host's provider-mapping assumption named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
