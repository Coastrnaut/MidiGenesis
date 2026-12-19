# Requirements Quality Checklist: MCP session song tools

**Purpose**: Unit tests for the requirements of MG-3757 (tool contract and safety)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are inputs, outputs, capabilities and side-effect classes specified for each of the four tools? [Completeness, contracts/session-song-tools.md]
- [x] CHK002 Are the id formats for songs and proposals defined? [Completeness, Spec §US1, data-model.md]
- [x] CHK003 Is the lifetime of a session song (session memory, closed with the session) stated? [Completeness, Spec §Edge Cases, §Assumptions]

## Requirement Clarity

- [x] CHK004 Is "role-scoped session" defined in observable terms? [Clarity, Spec §Clarifications]
- [x] CHK005 Is "commit" tied to a named mechanism (the service's validated atomic commit) and a named branch? [Clarity, Spec §FR-004, §FR-007]
- [x] CHK006 Is "brief" defined (MGL plan text) with the natural-language case placed out of scope? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK007 Are the refusal codes in the spec consistent with the contract's list? [Consistency, Spec §Edge Cases, §FR-005]
- [x] CHK008 Is the "no disk writes" rule consistent with MG-185's session contract and the service on a memory store? [Consistency, Spec §FR-006, plan.md]

## Acceptance Criteria Quality

- [x] CHK009 Does AC-1 define an observable reopen result (token and note count + 1)? [Measurability, Spec §SC-001]
- [x] CHK010 Is "no path" measurable for both schemas and results? [Measurability, Spec §US2, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK011 Are stale, no-op, locked, invalid-brief and unknown-id cases each specified with "nothing changes"? [Coverage, Spec §Edge Cases, §US1 scenario 4]
- [x] CHK012 Are limits (songs, proposals) tied to existing session limits? [Edge Case, Spec §Edge Cases]

## Safety

- [x] CHK013 Is it stated that MCP never acts as the person and never changes the person's main branch? [Security, Spec §FR-007]
- [x] CHK014 Is the capability model stated with no new capability and launch-grantable ones only? [Security, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
