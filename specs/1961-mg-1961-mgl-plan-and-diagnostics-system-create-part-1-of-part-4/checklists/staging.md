# Staging Requirements Checklist: Staged fix of a refused plan

**Purpose**: Requirements quality of the staging rule, no-silent-change rule, refusal codes, adoption path and the test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is "announced fix" defined, including which diagnostic and which fix are chosen? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are all fields of the staged-fix record and event listed? [Completeness, Spec §FR-002, Key Entities]
- [x] CHK003 Is a stable code given for every refusal case? [Completeness, Spec §FR-005, US2]
- [x] CHK004 Is the adoption path named, with who may take it? [Completeness, Spec §FR-004, US1/AC3]

## Requirement Clarity

- [x] CHK005 Is "the song does not change" stated in checkable terms (head revision, tracks, notes, attempt status)? [Clarity, Spec §FR-003, SC-001]
- [x] CHK006 Is it clear who may stage and who may adopt? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the meaning of `passes` defined (the same checks as adopting)? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 Do the refusal codes in the spec, data model and contract agree? [Consistency, Spec §FR-005]
- [x] CHK009 Does the 64 KiB limit match the existing repair limit? [Consistency, Spec §Clarifications]
- [x] CHK010 Are "staged proposal" and "kept for review" consistent with the product's staged-change rules (no autonomous promotion)? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK011 Are the success criteria countable (0 revisions, 1 event, 0 stored on refusal)? [Measurability, Spec §SC-001, SC-003]
- [x] CHK012 Is the planted fault named and its expected test outcome stated? [Measurability, Spec §FR-007, SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 Are a staged text that still fails and repeated staging covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is the read-only workspace covered? [Coverage, Spec §US2/AC3]
- [x] CHK015 Is "nothing is sent" stated for staging? [Coverage, Spec §FR-003]
- [x] CHK016 Is the scope boundary (no studio command or MCP tool in this part) stated? [Assumption, Spec §Assumptions]
