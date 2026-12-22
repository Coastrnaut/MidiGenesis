# Provenance Requirements Quality Checklist: MG-1833

**Purpose**: Unit tests for the requirements of the run provenance check
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Clarity

- [ ] CHK001 - Are the inputs (recorded calls, frozen plan, registration, wire log) each identified? [Clarity, Spec §Input, Assumptions]
- [ ] CHK002 - Is every drift kind named with what is compared? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK003 - Is the timeout source and its parsing specified? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK004 - Are the verdict, reason and exit codes specified? [Clarity, Spec §FR-004, Clarifications]

## Coverage and Safety

- [ ] CHK005 - Is a missing wire log handled so it can never pass? [Edge Case, Spec §FR-004, Edge Cases]
- [ ] CHK006 - Are read-only, no program start, no network and no credential reads stated? [Coverage, Spec §FR-005]
- [ ] CHK007 - Is the handling of secret-like values stated? [Coverage, Spec §FR-005, Edge Cases]
- [ ] CHK008 - Is malformed input refusal stated, with no report? [Coverage, Spec §FR-006]

## Acceptance and Open Points

- [ ] CHK009 - Are SC-001..SC-003 countable with synthetic fixtures only? [Measurability, Spec §Success Criteria, Assumptions]
- [ ] CHK010 - Are the open points (test name, wire-log field names, run-finish hook) stated with who decides? [Assumption, Spec §Assumptions]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
