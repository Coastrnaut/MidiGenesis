# Privacy and MCP Requirements Checklist: The MCP client is not told a damaged version's names

**Purpose**: Unit tests for the requirements of MG-4615
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Is every item the client must not learn listed (code, hash, version id, date, names, part)? [Completeness, Spec §FR-001] (reader T1R, 2026-12-24: right, after the fix: "part" was missing from FR-001 and is added)
- [x] CHK002 - Is what the person learns, and where, stated? [Completeness, Spec §FR-002] (reader T1R, 2026-12-24: right; the log, standard error, once per damaged object per run)
- [x] CHK003 - Are both non-head cases (merge base, older revision) and head damage covered? [Coverage, Spec §Clarifications] (reader T1R, 2026-12-24: right, after the fix: a Clarification now says head damage caught by the checks keeps the amendment's answers and head damage met inside a tool gets this feature's answer)

## Requirement Clarity

- [x] CHK004 - Are "head object", "non-head object" and "damage context" defined? [Clarity, Spec §Words] (reader T1R, 2026-12-24: right)
- [x] CHK005 - Is the client answer named exactly (`private.refused` and its existing text)? [Clarity, Spec §FR-001] (reader T1R, 2026-12-24: right; privateAnswer(), server.cpp:306-314)

## Requirement Consistency

- [x] CHK006 - Does the requirement agree with MG-4114 amendment 001 for the started and running cases? [Consistency, Spec §Facts] (reader T1R, 2026-12-24: right, after the fix: the old "No, it holds for every server" answer read as if it replaced the amendment's `send.rights_unconfirmed` for running-time head damage; a Clarification now keeps those answers)
- [x] CHK007 - Is it consistent that the command line and studio keep the MG-4114 words? [Consistency, Spec §FR-004] (reader T1R, 2026-12-24: right; the amendment says they are unchanged)

## Scenario Coverage

- [x] CHK008 - Are non-damage tool errors (stale, locked) stated as unchanged? [Coverage, Spec §FR-003] (reader T1R, 2026-12-24: right)
- [x] CHK009 - Is damage met during a write, with its report, covered? [Edge Case, Spec §Edge Cases] (reader T1R, 2026-12-24: right; the edge case and the plan's refusedWith rule, song_workspace_tools.cpp:386-387)
- [x] CHK010 - Is the case of several damaged objects covered for log and answer? [Edge Case, Spec §Edge Cases] (reader T1R, 2026-12-24: right, after the fix: "once" is now defined as once per server run, matching the plan)

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 be measured from the client answers alone? [Measurability, Spec §SC-001] (reader T1R, 2026-12-24: right)
- [x] CHK012 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003] (reader T1R, 2026-12-24: right, after the fix: FR-005 names the test file and SC-003 the new slots and the log)

## Owner and Dependencies

- [x] CHK013 - Is the MCP tool text marked as waiting for the owner's yes? [Gap, Spec §FR-001] (reader T1R, 2026-12-24: right; FR-001 now also says where the yes is recorded)
- [x] CHK014 - Are the dependencies on MG-4114 and MG-4303 stated? [Dependency, Spec §Assumptions] (reader T1R, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
