# Handoff Launch Requirements Quality Checklist: MG-2518

**Purpose**: Unit tests for the requirements of the handoff launch step, approval record and first-result provenance (preservation, route, consent, stale route, provenance, old route, privacy, test planting, traceability)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Completed-Task Preservation

- [ ] CHK001 Are all task states the launch step refuses listed (done, running, waiting for review, unresolved request or loop turn)? [Completeness, Spec §FR-002]
- [ ] CHK002 Is it required that a refusal sends nothing and creates no request? [Clarity, Spec §FR-002]
- [ ] CHK003 Is the launch step required as the one path for every session continuation, with the studio wiring named as a split? [Completeness, Spec §FR-001, §Clarifications]

## Route Resolution

- [ ] CHK004 Is the route source defined as the current assignment only? [Clarity, Spec §FR-003]
- [ ] CHK005 Is the outcome for an unresolvable route defined, with no fallback and no switch? [Completeness, Spec §FR-003, §Edge Cases]
- [ ] CHK006 Is the offline route's behaviour (no provider, no consent) specified? [Coverage, Spec §Edge Cases]

## Consent

- [ ] CHK007 Is consent required to be rechecked before the first call on a provider route, including after withdrawal? [Completeness, Spec §FR-004, §Edge Cases]

## Approval and Stale Route

- [ ] CHK008 Are all fields of the approval record listed, including how partial applies are recorded? [Completeness, Spec §FR-005, §Edge Cases]
- [ ] CHK009 Is the scope fingerprint defined precisely (what it covers and excludes)? [Clarity, Spec §Clarifications, §FR-005]
- [ ] CHK010 Is "stale route" defined in checkable terms (version and profile against the approval)? [Clarity, Spec §FR-008]
- [ ] CHK011 Is the behaviour defined both with a named approval and without one? [Coverage, Spec §FR-008, §Clarifications]
- [ ] CHK012 Is the case of two handoffs of the same task specified? [Edge Case, Spec §Edge Cases]

## Provenance

- [ ] CHK013 Are the provenance fields of a handed-off result listed (profile, model, approval id, version, fingerprint)? [Completeness, Spec §FR-006]
- [ ] CHK014 Is exclusion of the previous profile from result provenance stated, and consistent with the approval keeping it as history? [Consistency, Spec §FR-007, §Clarifications]
- [ ] CHK015 Is it stated that the provenance names only the route actually used? [Clarity, Spec §FR-007]

## Old Route and Compatibility

- [ ] CHK016 Is behaviour for tasks without any approval (creation assignment, older workspaces) defined byte for byte? [Coverage, Spec §FR-009, §SC-004]
- [ ] CHK017 Are the existing MG-461 tests required to pass unchanged? [Coverage, Spec §FR-009]

## Privacy and Honesty

- [ ] CHK018 Is it required that neither record holds prompts, responses, credentials, e-mail or paths, with the context referenced by fingerprint? [Non-Functional, Spec §FR-010]
- [ ] CHK019 Are mock results required to stay labelled mock? [Non-Functional, Spec §Edge Cases]

## Acceptance Criteria and Test Planting

- [ ] CHK020 Are the success criteria numeric and checkable (0 sends, 100% of runs, 0 occurrences)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK021 Is a planted case with the MG-461 behaviour required for each AC, and is its failure meaningful (real send counts)? [Traceability, Spec §FR-011, Story 1 scenario 5]
- [ ] CHK022 Are tests limited to scripted providers and planted workspaces (zero outbound, 0 USD)? [Measurability, Spec §FR-011]

## Scope and Traceability

- [ ] CHK023 Does each AC map to stories, FRs, SCs and a named test? [Traceability, Spec §Traceability]
- [ ] CHK024 Is the read-only CLI read-out specified, including that it sends and changes nothing? [Completeness, Spec §FR-012]
- [ ] CHK025 Are the budget-exhausted-between-handoff-and-launch case and its refusal specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK026 Are dependencies (MG-461, MG-494, MG-360, MG-363, MG-486, MG-485) and the host's provider-mapping assumption named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
