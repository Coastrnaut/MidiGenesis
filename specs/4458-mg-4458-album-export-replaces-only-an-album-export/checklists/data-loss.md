# Data-loss Requirements Checklist: MG-4458

**Purpose**: Review that the requirements for leftovers, put-back and the parent-folder lock leave no path to losing a
person's album, before analyze and implement.
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer (the build agent, reviewing at the lead's request per CLAUDE.md) found the requirement
written well enough; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is it stated that no leftover folder is ever changed or removed, in every outcome, refusals included? [Completeness, Spec §FR-001]
- [x] CHK002 Are all the conditions for a put-back listed (T missing, exactly one `.mgold-`, passes the FR-013 check), and is every other case stated to move nothing? [Completeness, Spec §FR-002]
- [x] CHK003 Is the case of a failed put-back defined, with its outcome and wording? [Exception Flow, Spec §Edge Cases]
- [x] CHK004 Is the scope of the lock defined from the first read to the final removal, so the put-back and both checks are inside it? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK005 Is the case where the lock cannot be created defined (refused, nothing changed)? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 Is a leftover folder name defined exactly (prefix, 16 lower-case hex), with similar names excluded? [Clarity, Spec §Story 2, §FR-001]
- [x] CHK007 Is the bounded wait quantified (10 s) and the end-to-end bound measurable (15 s)? [Measurability, Spec §FR-003, §SC-003]
- [x] CHK008 Is the kill point (between the two moves) defined by a named test-only pause read only when set? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK009 Do the spec and contracts/album-export-leftovers.md give the same codes and owner wording for busy, leftovers, put-back and put-back failure? [Consistency]
- [x] CHK010 Is the J.md AC-1/AC-2 conflict with MG-4721 resolved and recorded as a reversible lead decision? [Conflict, Spec §Lead decisions]
- [x] CHK011 Is the behaviour after a put-back consistent with MG-4721 (refused without `--overwrite`, replaced with it)? [Consistency, Spec §Clarifications, §Story 1]

## Scenario and Test Coverage

- [x] CHK012 Does each data-loss rule have its own planted test that goes red without the rule (ALB-074..077)? [Coverage, Spec §FR-006, §SC-004]
- [x] CHK013 Is a changed set-aside copy (a person's edits) covered: left in place, named, never overwritten? [Coverage, Spec §Clarifications, §Story 1]
- [x] CHK014 Is a half-written `.mgtmp-` excluded from the put-back? [Edge Case, Spec §Edge Cases]

## Notes

- All new texts are owner wording, marked in the spec and the contract.
- CHK001, CHK002, CHK006, CHK009 and CHK011 to CHK013 ticked by hand from the outside reader's `closeout/converge-small-g14.md` (read
  at df291d4928).
