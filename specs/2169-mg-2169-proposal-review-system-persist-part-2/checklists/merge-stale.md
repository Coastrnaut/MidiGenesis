# Merge an older proposal checklist: MG-2169

**Purpose**: Are asking, checking and refusing described without gaps?
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is it stated how the person asks, and that no setting can ask for them? [Clarity, Spec FR-002]
- [X] CHK002 Is the behaviour without the option stated? [Completeness, Spec FR-001]
- [X] CHK003 Is "disjoint" defined by a list of compared things? [Clarity, Spec FR-003]
- [X] CHK004 Is the range defined for a proposal that changes more than notes? [Coverage, Spec Edge Cases]
- [X] CHK005 Are locks, validity and version checks named for the result? [Completeness, Spec FR-005]
- [X] CHK006 Is the state after each refusal stated? [Completeness, Spec FR-006]
- [X] CHK007 Is a dry run covered? [Coverage, Spec US1]
- [X] CHK008 Is the race with another edit covered? [Edge Case, Spec Edge Cases]
- [X] CHK009 Is the existing accept against the newest version kept apart? [Consistency, Spec Edge Cases]
- [X] CHK010 Is the completion rate left out of the product requirements? [Scope, Spec Assumptions]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: an option in the call itself.
- CHK002: Met: exactly as before, with SC-003 as the measure.
- CHK003: Met: chords, key, meter, tempo, sections, own tracks, tracks of the same role.
- CHK004: Met: the whole song, every track read.
- CHK005: Met: the existing accept path with all three.
- CHK006: Met: song and proposal unchanged, exit code 7, refusal recorded.
- CHK007: Met: scenario 3 and the contract.
- CHK008: Met: refused as stale.
- CHK009: Met: the last edge case and a clarification.
- CHK010: Met: research owns it.

## Second review 2026-12-13

All items were unticked and read again, with src/workspace/stale_edit.cpp, src/cli/studio/studio_proposals.cpp and both tests at hand. All ten
are met: the option, the default, the list of compared things, the range, the result checks, the state after a refusal, the dry run, the race,
the newest-version accept and the scope are each stated in the spec, and the program does what they say.
