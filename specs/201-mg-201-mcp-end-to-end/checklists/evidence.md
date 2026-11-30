# Evidence and Offline Requirements Checklist: MG-201 MCP end-to-end

**Purpose**: Reviewer-owned unit tests for the end-to-end, evidence-separation and offline requirements
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is
complete. Generated items are left unchecked. `/speckit-implement` reads this state but never changes markers.

## Requirement Completeness

- [x] CHK001 - Are all four phases (compose, analyze, revise, export) mapped to concrete session steps with oracles? [Completeness, Spec §FR-001]
- [x] CHK002 - Are both protocol eras required in the same process, with the steps of each listed? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the manual recipe required for both hosts, with the observed/documented status of each? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "mock protocol evidence" defined so it cannot be confused with a model session? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "offline" stated as checkable conditions rather than an assurance? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "unchanged workspace" defined (content digest before and after)? [Clarity, Spec §SC-002]

## Consistency and Measurability

- [x] CHK007 - Do the evidence locations in the spec, plan and documentation agree? [Consistency, Spec §FR-005]
- [x] CHK008 - Is the protection of the real-client file measurable (recorded hash checked by a test)? [Measurability, Spec §SC-003]
- [x] CHK009 - Is the minimum number of tool calls and the exit-time bound stated numerically? [Measurability, Spec §SC-001, §SC-002]

## Scenario Coverage

- [x] CHK010 - Is the failure path (a step fails, the server is still terminated) specified? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the absence of Python on the build machine addressed? [Edge Case, Spec §Assumptions]
- [x] CHK012 - Is it explicit that no Claude Desktop claim is made without an observed handshake? [Assumption, Spec §Edge Cases]

## Notes

- Reviewer-owned; items intentionally unchecked.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted session kept apart from the real-client evidence.
