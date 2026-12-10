# Permanent Count Check Requirements Checklist: MG-1126

**Purpose**: Requirements-quality review of the permanent count check and the final recount (reviewer: lead at merge)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are R8F44-AC01 and AC02 each mapped to named planted cases? [Completeness, Spec §Test map]
- [x] CHK002 Is the file list's source (tracked only, without specs/ and holdout) stated? [Completeness, Clarifications]
- [x] CHK003 Is the rule-version change from v1 to v2 required to be recorded with the differing paths? [Completeness, Spec §FR-003]
- [x] CHK004 Is there a rule for a legitimate, temporary rise in the total (for example the 7 paper files added on merge, record 1 section 9)? [Gap]

## Requirement Clarity

- [x] CHK005 Is "narrow pattern" defined (no whole top-level folder; prose data needs a reader)? [Clarity, Spec §FR-002]
- [x] CHK006 Is the ratchet's value and update rule defined? [Clarity, Clarifications]
- [x] CHK007 Is the record comparison output defined? [Clarity, data-model]

## Requirement Consistency

- [x] CHK008 Is the document definition consistent between MG-1053's tool and the new rule version? [Consistency, Clarifications]
- [x] CHK009 Is the owner-rule scope (outside `specs/`) consistent with the spec-absence fixture of MG-1053? [Consistency]
- [x] CHK010 Do the per-wave record steps of MG-1123..MG-1125 use this feature's `--record` mode consistently? [Consistency, Spec §Test map]

## Acceptance Criteria Quality

- [x] CHK011 Are the 6 planted cases enumerated with expected outcomes? [Measurability, Spec §FR-004]
- [x] CHK012 Is the final total target exact (at or under 39, 0 UNKNOWN, 0 record differences)? [Measurability, Spec §SC-002..003]

## Scenario and Edge Coverage

- [x] CHK013 Is the "new document added later" case covered? [Edge Case]
- [x] CHK014 Are untracked files excluded explicitly? [Edge Case]
- [x] CHK015 Is the holdout rule stated for the walk and the list? [Coverage]
- [x] CHK016 Are the MG-1053 constraints (no process, no network) kept? [Coverage, Spec §FR-007]

## Notes

- Reviewed 2026-12-10: 16/16 ticked after a spec fix (FR-009: the ratchet rises only with a new count record naming each added path, reason and owner approval; edge case added).
