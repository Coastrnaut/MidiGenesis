# Requirements Quality Checklist: MG-329 Workbench bridge

**Purpose**: Reviewer audit of the workbench bridge requirements (preview hash equality, candidate persistence,
regression, locks/revisions, offline, durability, human control, privacy, accessibility, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md) | [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; items stay unchecked for
the lead.

## Requirement Completeness

- [x] CHK001 - Is the "preview hash" defined precisely (which content it covers)? [Completeness, Spec §Clarifications]
- [x] CHK002 - Is the persistence point (before the preview is shown as available) stated? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the fields of the preview record listed? [Completeness, Spec §Key Entities]
- [x] CHK004 - Is audition's source (persisted versus in-memory candidate) specified? [Completeness, Spec §FR-005]

## Requirement Clarity and Consistency

- [x] CHK005 - Is acceptance defined as committing exactly the persisted candidate rather than recomputing it? [Clarity, Spec §FR-002]
- [x] CHK006 - Are stale, tampered, read-only and storage-failure refusals consistent with MG-327 error semantics? [Consistency, Spec §FR-004, §Edge Cases]
- [x] CHK007 - Is the authorship of candidates (agent) versus approvals (person) consistent with the service rules? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 - Can SC-001..SC-004 be measured by automated tests? [Measurability, Spec §Success Criteria]
- [x] CHK009 - Is "no regressions" tied to named existing tests? [Measurability, Spec §SC-003]

## Coverage

- [x] CHK010 - Are duplicate previews of the same proposal and base addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Are refused previews (locked target, detached plan) addressed with no persistence? [Exception Flow, Spec §Edge Cases]

## Non-Functional

- [x] CHK012 - Are offline/no-network and no-personal-data constraints stated (branch names, reasons)? [Security, Spec §FR-007, plan §Constitution]
- [x] CHK013 - Is the preview hash and save state required as visible text (accessibility)? [Accessibility, contract]
- [x] CHK014 - Is candidate retention (never deleted here) stated? [Durability, Spec §Assumptions]

## Dependencies and Evidence

- [x] CHK015 - Are dependencies on MG-293, MG-320, MG-322, MG-327 and MG-328 documented? [Dependency, Spec §Design basis]
- [x] CHK016 - Is it stated that evidence is automated and no listening evidence is claimed for audition? [Evidence, plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; one-version-per-gesture, plan detach on manual edits, hash-exact candidate acceptance, durable session record and host-bound MCP proposals cross-checked against tests.
