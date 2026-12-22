# Cache Hint Requirements Quality Checklist: MG-1951

**Purpose**: Unit tests for the requirements of the discovery and tool-list cache hints
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Completeness

- [x] CHK001 - Are both methods (server/discover, tools/list) named as carrying the hints? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the exact values for each method and server kind given? [Completeness, Spec §FR-002, contracts/cache-hints.md]

## Clarity

- [x] CHK003 - Are "public" and "private" defined in terms a reader can apply? [Clarity, Spec §Assumptions]
- [x] CHK004 - Is the ttl for the song workspace host's list stated, not implied? [Clarity, Spec §Clarifications]

## Consistency

- [x] CHK005 - Do the new values follow the same rule as the existing resources and prompts hints? [Consistency, Spec §FR-002]
- [x] CHK006 - Is "legacy unchanged" consistent with the golden update requirement (only modern goldens change)? [Consistency, Spec §FR-003, §FR-004]

## Coverage

- [x] CHK007 - Are error replies (bad cursor) addressed? [Coverage, Spec §Edge Cases]
- [x] CHK008 - Is a planted variant defined? [Coverage, Spec §SC-002, §Clarifications]

## Traceability

- [x] CHK009 - Is the golden change required to be made by its tool and named? [Traceability, Spec §FR-004]
