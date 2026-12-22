# Provenance Requirements Quality Checklist: MG-1833

**Purpose**: Unit tests for the requirements of the run provenance check
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Clarity

- [x] CHK001 - Are the inputs (recorded calls, frozen plan, registration, wire log) each identified? [Clarity, Spec §Input, Assumptions] — Met: Input (smallest testable reading) and Assumptions (attempt records, plan steps, registration, wire log).
- [x] CHK002 - Is every drift kind named with what is compared? [Completeness, Spec §FR-001..FR-003] — Met: FR-001 (count, order, command line, exit), FR-002 (requested, served, effort), FR-003 (timeout).
- [x] CHK003 - Is the timeout source and its parsing specified? [Clarity, Spec §FR-003, Clarifications] — Met: FR-003 and Clarifications Q1 (`--timeout N` or `--timeout=N`; missing or two values mismatch).
- [x] CHK004 - Are the verdict, reason and exit codes specified? [Clarity, Spec §FR-004, Clarifications] — Met: FR-004 and Clarifications Q2 (0 pass, 5 not_run provenance_mismatch, 7 malformed).

## Coverage and Safety

- [x] CHK005 - Is a missing wire log handled so it can never pass? [Edge Case, Spec §FR-004, Edge Cases] — Met: FR-004 and Edge Cases (missing wire log is never a pass).
- [x] CHK006 - Are read-only, no program start, no network and no credential reads stated? [Coverage, Spec §FR-005] — Met: FR-005 and Edge Cases (no program start, network or credentials).
- [x] CHK007 - Is the handling of secret-like values stated? [Coverage, Spec §FR-005, Edge Cases] — Met: FR-005 and Edge Cases (secret-like values shown as a placeholder).
- [x] CHK008 - Is malformed input refusal stated, with no report? [Coverage, Spec §FR-006] — Met: FR-006 and Clarifications Q2 (exit 7, no report).

## Acceptance and Open Points

- [x] CHK009 - Are SC-001..SC-003 countable with synthetic fixtures only? [Measurability, Spec §Success Criteria, Assumptions] — Met: SC-001..SC-003 with synthetic fixtures (Assumptions); SC-002 now counts all 9 drift kinds (fixed in this review).
- [x] CHK010 - Are the open points (test name, wire-log field names, run-finish hook) stated with who decides? [Assumption, Spec §Assumptions] — Met: Assumptions: test name via a ledger wording note, wire-log names by research, run-finish hook a later lead id (owner named in this review).

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
