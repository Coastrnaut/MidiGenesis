# Ledger Requirements Checklist: Attempt ledger network claim and double-halt rule

**Purpose**: Review the MG-1325 requirements before tasks and analyze
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-writing criterion met.

## Completeness

- [x] CHK001 Are both labels and the condition for each defined? [Completeness, Spec §FR-001]
- [x] CHK002 Is the capture's required content defined (fields, types)? [Completeness, Spec §Key Entities]
- [x] CHK003 Are refusal codes named for egress seen, malformed capture and double halt? [Completeness, Spec §US1-3, §US2-2, §Edge Cases]
- [x] CHK004 Is the reader's handling of an unlabelled "none" defined? [Completeness, Spec §FR-003]
- [x] CHK005 Is the list output for double halts defined in both forms? [Completeness, Spec §US2-3]

## Clarity

- [x] CHK006 Is "provider halt" defined by a specific status? [Clarity, Spec §Edge Cases]
- [x] CHK007 Is it clear who writes the label (tool, not operator)? [Clarity, Clarifications Q1]
- [x] CHK008 Is it clear which attempts the double-halt refusal applies to? [Clarity, Clarifications Q2]

## Consistency

- [x] CHK009 Is the byte-compatibility of old lines stated consistently with the new optional fields? [Consistency, Spec §FR-004, §US1-5]
- [x] CHK010 Is the lane switch covered by the same rule? [Consistency, Spec §Edge Cases]

## Measurability and Coverage

- [x] CHK011 Does each AC map to one named test with its scenarios counted? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK012 Is the non-halt rerun case (attempt 2 ok) covered? [Coverage, Spec §US2-4]
- [x] CHK013 Is it stated what the ledger keeps of the capture (hash only)? [Privacy, Clarifications Q3]
- [x] CHK014 Is the scope limited to recording and checking, not capturing traffic? [Scope, Spec §Assumptions]

## Review record

First ticked in bulk (not a review). Reviewed item by item against the spec, plan and contract on 2026-12-20, after the
code was written. Five items were not met and were unticked, then ticked again after these fixes:

- CHK002: the schema id and the 0-or-more rule were missing from the capture's definition.
- CHK003: FR-002 named no codes; the two usage errors were not in the spec.
- CHK004: FR-003 left out a declared claim with a hash and a hash without a claim.
- CHK008: the story said "attempt 3" where the rule is any attempt after the second halt.
- CHK011: the skipped-attempt scenario and the edge cases were not counted in the success criteria.
