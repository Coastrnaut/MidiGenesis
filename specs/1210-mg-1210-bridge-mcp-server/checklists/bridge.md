# Requirements Quality Checklist: tool bridge MCP server (MG-1210)

**Purpose**: Unit tests for the requirements of tool-set fidelity, forwarding, refusal and isolation, and failure handling
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Tool-set fidelity

- [x] CHK001 - Is "byte for byte" defined with the serialization it is measured against? [Clarity, Spec §FR-002, research R4]
- [x] CHK002 - Is the order of listed tools specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is it stated whether the tool list may change during a loop? [Completeness, Spec Edge Cases]

## Forwarding

- [x] CHK004 - Are the forwarded fields (name, input, call id) and the returned fields (text, error flag) fully listed? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK005 - Is the mapping of a parent error answer to the CLI answer defined? [Clarity, contracts/pipe-protocol.md]
- [x] CHK006 - Is the pipe message format specified in one place both sides use? [Consistency, contracts/pipe-protocol.md]

## Refusal and isolation

- [x] CHK007 - Is the refusal answer for an unlisted tool specified (kind and message) and is "no input forwarded" stated? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK008 - Are all reachable methods enumerated, with the answer for any other method? [Completeness, Spec §FR-001, contracts/mcp-subset.md]
- [x] CHK009 - Is the absence of file, process and network access stated as a testable requirement? [Measurability, Spec §FR-005]
- [x] CHK010 - Are the owner's CLI-default rulings that touch the bridge cited with time and wording? [Traceability, Spec Assumptions]

## Failure handling

- [x] CHK011 - Are closed, silent and malformed pipe cases each defined with a bound and an outcome? [Completeness, Spec §FR-006, Clarifications]
- [x] CHK012 - Is the message size bound quantified for both directions? [Clarity, Spec §FR-007]
- [x] CHK013 - Is the no-retry / no-resend rule stated? [Completeness, Spec §FR-006]
- [x] CHK014 - Are notification and malformed-JSON inputs from the CLI covered? [Edge Case, Spec Edge Cases]

## Acceptance quality

- [x] CHK015 - Is each success criterion a count, percentage or time? [Measurability, Spec §SC-001..004]
- [x] CHK016 - Is the boundary with MG-1211 (host) and MG-1215 (mg_real_run wiring) stated? [Scope, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
