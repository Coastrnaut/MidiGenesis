# Persistence Requirements Checklist: MG-2462 Extends MG-356 Persistence end-to-end

**Purpose**: Unit tests for the requirements writing of MG-2462
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 (taken back 2026-12-31: section 28, describes the withdrawn AC-1) - Is the idempotency key defined from stored data only, with its source named? [Completeness, Spec §FR-001]
- [ ] CHK002 (taken back 2026-12-31: section 28, describes the withdrawn AC-1) - Is the meaning of "candidate list" tied to one named list in the product? [Clarity, Spec §FR-002]
- [x] CHK003 - Are the "pending queues" enumerated? [Completeness, Spec §Key Entities]
- [x] CHK004 - Are the fields of a note in the note sequence and their order specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 (taken back 2026-12-31: section 28, describes the withdrawn AC-1) - Is it stated which delivery of a key is listed and what happens to the others? [Clarity, Spec §FR-002, §FR-003]
- [x] CHK006 - Is "independent code" defined (what it must not reuse)? [Ambiguity, Spec §FR-006, Assumptions]
- [x] CHK007 - Is it stated at which point the killed run is compared (after the person's Recover)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 - Do FR-004 and the Assumptions agree that no stored field is added? [Consistency]
- [ ] CHK009 (taken back 2026-12-31: section 28, describes the withdrawn AC-1) - Is the "not approvable from the list" rule consistent with folded proposals staying pending? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK010 - Does each AC have a named test and a planted case it must reject? [Measurability, Spec §FR-007]
- [x] CHK011 - Are SC-001..SC-003 countable (entries, stages, detected changes)? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK012 (taken back 2026-12-31: section 28, describes the withdrawn AC-1) - Are chains longer than two, identical retried results and missing journal entries covered? [Edge Case]
- [x] CHK013 - Is the state that a graceful close and a Recover may legitimately differ in (session wording) excluded explicitly? [Gap]
- [x] CHK014 - Is the read-only opener case excluded from the comparison with a stated reason? [Edge Case]

## Non-Functional and Constraints

- [x] CHK015 - Is "reopen sends nothing" kept as a requirement? [Spec §FR-008]
- [ ] CHK016 (taken back 2026-12-31: section 28, describes the withdrawn AC-1) - Is a bound on retry-chain walking stated so a corrupt chain cannot loop? [Gap]
- [x] CHK017 - Are stored records' exact bytes and hashes required to stay unchanged? [Spec §FR-004]

## Notes

- Review 2026-12-22: 17/17 ticked after fixes. CHK013: FR-005 now excludes session status wording and events from
  the comparison, with the reason. CHK016: FR-001 now bounds the chain walk at 64 links (longer or broken = own key).
