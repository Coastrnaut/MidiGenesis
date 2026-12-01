# Requirements Quality Checklist: MG-330 Composer session bridge

**Purpose**: Reviewer audit of the session bridge requirements (panel recreation, durable session, restore without
network, regression, locks/revisions, durability, human control, privacy, accessibility, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md) | [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; items stay unchecked for
the lead.

## Requirement Completeness

- [ ] CHK001 - Is the owner of session state (service, not panel) stated together with its lifetime? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK002 - Are the contents of the durable session record listed, including what is deliberately not persisted? [Completeness, Spec §Clarifications, §Assumptions]
- [ ] CHK003 - Are the persistence points (after each run, approval, rejection, cancellation) enumerated? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the restored state of unfinished work (interrupted) defined? [Completeness, Spec §FR-004]

## Requirement Clarity and Consistency

- [ ] CHK005 - Is "switch workspaces" defined precisely enough to test (panel destroyed and recreated; workspace reopened)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Are restored approvals held to the same base-token, lock and hash checks as live approvals? [Consistency, Spec §FR-005]
- [ ] CHK007 - Is legacy-mode behaviour (no persistence across restarts) stated consistently with FR-006? [Consistency, Spec §Clarifications, §FR-006]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 measurable by automated tests (proposal survival, record listing, zero provider calls)? [Measurability, Spec §Success Criteria]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are damaged or unknown session records addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is a missing candidate for a restored proposal addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Are read-only workspaces addressed for restore and approval? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is starting a new session over a saved one addressed (previous candidates kept)? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is a run that continues while no panel exists addressed? [Coverage, Spec §US1/AC2]

## Non-Functional

- [ ] CHK014 - Is "no network, no provider, no consent prompt on reopen" stated as a requirement? [Security, Spec §FR-004, §SC-003]
- [ ] CHK015 - Is it stated that the record holds no credentials, paths or transcripts? [Privacy, Gap]
- [ ] CHK016 - Are accessible names and keyboard behaviour of existing session controls required to stay unchanged? [Accessibility, Spec §FR-006]

## Dependencies and Evidence

- [ ] CHK017 - Are dependencies on MG-327, MG-328 and MG-329 and the deferral to MG-357+ documented? [Dependency, Spec §Design basis, §Assumptions]
- [ ] CHK018 - Is it stated that evidence is automated (no human or provider evidence)? [Evidence, plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
