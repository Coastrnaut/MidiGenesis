# Privacy and MCP Requirements Checklist: The MCP client is not told a damaged version's names

**Purpose**: Unit tests for the requirements of MG-4615
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Is every item the client must not learn listed (code, hash, version id, date, names, part)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is what the person learns, and where, stated? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are both non-head cases (merge base, older revision) and head damage covered? [Coverage, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK004 - Are "head object", "non-head object" and "damage context" defined? [Clarity, Spec §Words]
- [ ] CHK005 - Is the client answer named exactly (`private.refused` and its existing text)? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK006 - Does the requirement agree with MG-4114 amendment 001 for the started and running cases? [Consistency, Spec §Facts]
- [ ] CHK007 - Is it consistent that the command line and studio keep the MG-4114 words? [Consistency, Spec §FR-004]

## Scenario Coverage

- [ ] CHK008 - Are non-damage tool errors (stale, locked) stated as unchanged? [Coverage, Spec §FR-003]
- [ ] CHK009 - Is damage met during a write, with its report, covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is the case of several damaged objects covered for log and answer? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001 be measured from the client answers alone? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003]

## Owner and Dependencies

- [ ] CHK013 - Is the MCP tool text marked as waiting for the owner's yes? [Gap, Spec §FR-001]
- [ ] CHK014 - Are the dependencies on MG-4114 and MG-4303 stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
