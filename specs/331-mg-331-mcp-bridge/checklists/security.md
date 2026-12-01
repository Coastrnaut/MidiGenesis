# Requirements Quality Checklist: MG-331 MCP bridge (security and control)

**Purpose**: Reviewer audit of the MCP bridge requirements (no direct storage access, grants, locks and revisions,
host-bound identity, human approval, privacy, regression, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md) | [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; items stay unchecked for
the lead.

## Requirement Completeness

- [ ] CHK001 - Is the complete list of exposed operations stated, together with the explicit list of operations that must not exist (approve, restore, merge, lock, main write)? [Completeness, Spec §FR-003, §Clarifications]
- [ ] CHK002 - Is the required capability for every operation specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the storage location and authorship of MCP candidates specified? [Completeness, Spec §FR-004, §Clarifications]
- [ ] CHK004 - Is the person's approval path for MCP candidates specified with its checks? [Completeness, Spec §FR-007, §US2]

## Requirement Clarity

- [ ] CHK005 - Is "cannot write directly to the database" defined by objective, checkable means? [Clarity, Spec §FR-001, §Clarifications]
- [ ] CHK006 - Is the binding of caller identity (host, not arguments) stated unambiguously? [Clarity, Spec §FR-002]
- [ ] CHK007 - Are input bounds (token format, score size, reason length) quantified? [Clarity, Spec §FR-006, data-model]

## Requirement Consistency

- [ ] CHK008 - Are MCP refusals (stale, locked, read-only) consistent with MG-327..MG-330 codes? [Consistency, Spec §US1/AC3]
- [ ] CHK009 - Is the "unchanged built-in catalog" requirement consistent with registering new tools? [Consistency, Spec §FR-008, §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-003 measurable by automated tests without a real assistant? [Measurability, Spec §Success Criteria]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are unknown/extra arguments (identity, path, SQL, branch) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is an unbound server (no workspace) covered? [Edge Case, Gap]
- [ ] CHK013 - Are quota and deadline refusals covered by reference to existing policy? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is approving the same candidate twice covered? [Exception Flow, Spec §US2/AC2]

## Non-Functional

- [ ] CHK015 - Are offline/no-network and no-path/no-credential requirements stated for arguments and results? [Security, Spec §FR-001, §FR-006]
- [ ] CHK016 - Is auditing without arguments or results required? [Observability, Spec §FR-005]

## Dependencies and Evidence

- [ ] CHK017 - Are dependencies on MG-183, MG-196, MG-199, MG-322 and MG-329 listed, and is the workspace-enabled executable deferred explicitly? [Dependency, Spec §Design basis, §Assumptions]
- [ ] CHK018 - Is it stated that evidence is automated and uses no real assistant or external host? [Evidence, research]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
