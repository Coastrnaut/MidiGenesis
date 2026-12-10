# Permanent Count Check Requirements Checklist: MG-1126

**Purpose**: Requirements-quality review of the permanent count check and the final recount (reviewer: lead at merge)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are R8F44-AC01 and AC02 each mapped to named planted cases? [Completeness, Spec §Test map]
- [ ] CHK002 Is the file list's source (tracked only, without specs/ and holdout) stated? [Completeness, Clarifications]
- [ ] CHK003 Is the rule-version change from v1 to v2 required to be recorded with the differing paths? [Completeness, Spec §FR-003]
- [ ] CHK004 Is there a rule for a legitimate, temporary rise in the total (for example the 7 paper files added on merge, record 1 section 9)? [Gap]

## Requirement Clarity

- [ ] CHK005 Is "narrow pattern" defined (no whole top-level folder; prose data needs a reader)? [Clarity, Spec §FR-002]
- [ ] CHK006 Is the ratchet's value and update rule defined? [Clarity, Clarifications]
- [ ] CHK007 Is the record comparison output defined? [Clarity, data-model]

## Requirement Consistency

- [ ] CHK008 Is the document definition consistent between MG-1053's tool and the new rule version? [Consistency, Clarifications]
- [ ] CHK009 Is the owner-rule scope (outside `specs/`) consistent with the spec-absence fixture of MG-1053? [Consistency]
- [ ] CHK010 Do the per-wave record steps of MG-1123..MG-1125 use this feature's `--record` mode consistently? [Consistency, Spec §Test map]

## Acceptance Criteria Quality

- [ ] CHK011 Are the 6 planted cases enumerated with expected outcomes? [Measurability, Spec §FR-004]
- [ ] CHK012 Is the final total target exact (at or under 39, 0 UNKNOWN, 0 record differences)? [Measurability, Spec §SC-002..003]

## Scenario and Edge Coverage

- [ ] CHK013 Is the "new document added later" case covered? [Edge Case]
- [ ] CHK014 Are untracked files excluded explicitly? [Edge Case]
- [ ] CHK015 Is the holdout rule stated for the walk and the list? [Coverage]
- [ ] CHK016 Are the MG-1053 constraints (no process, no network) kept? [Coverage, Spec §FR-007]

## Notes

- Items are reviewed against spec.md, plan.md and data-model.md before `/speckit-analyze`.
