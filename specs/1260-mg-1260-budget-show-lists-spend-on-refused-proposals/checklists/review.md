# Requirements Review Checklist: `budget show` lists spend on refused proposals

**Purpose**: Requirements-quality review (completeness, clarity, consistency, spend safety, privacy, offline)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Are all fields of a refused-proposal line specified, and do spec, data model and contract use the same field names? [Completeness, Consistency, Spec §FR-004]
- [x] CHK002 Is the subtotal defined, including how attempts shared by several proposals of one run are counted? [Completeness, Gap]
- [x] CHK003 Are the refusal codes that count closed and named? [Completeness, Spec §FR-003]
- [x] CHK004 Is the missing-session refusal (code, exit, nothing sent) specified? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 Is "latest decision" defined for a proposal refused, then accepted or rejected? [Clarity, Spec §FR-004]
- [x] CHK006 Is "billed" defined for the mock (reported tokens, 0 USD)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK007 Does FR-003 (state unchanged) agree with the edge case that a refused proposal can be accepted later? [Consistency]
- [x] CHK008 Does SC-002 (session total unchanged) agree with FR-004 ("beside the unchanged usage")? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-003 countable? [Measurability]
- [x] CHK010 Does AC-1 include the planted failing case (cost merged into the session total only)? [Acceptance]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the case of a budget limit reached in the middle of a charged role run defined (no resend, reported)? [Edge Case, Gap]
- [x] CHK012 Are repeated refusals, uncharged runs, unknown cost and dry runs defined? [Edge Case]

## Spend Safety, Privacy and Offline

- [x] CHK013 Is reservation before dispatch required for charged role runs? [Spend, Spec §FR-001]
- [x] CHK014 Is the opt-in nature (no change without the flag) stated? [Spec §US2, §Assumptions]
- [x] CHK015 Are records restricted to ids, labels, codes and counts? [Privacy, Spec §FR-006]
- [x] CHK016 Is the offline, mock-only test rule stated? [Spec §FR-007]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
- Review 2026-12-12 (lead agent): 16/16 met after three fixes. CHK001: FR-004, data-model.md and the contract now use
  one field list. CHK002: subtotal counts each attempt once (edge case for one run staging several proposals). CHK011:
  edge case for a budget limit reached mid-run (not sent, reported, no resend).
