# Send Safety and Privacy Checklist: usage-reader-shared

**Purpose**: Requirements-quality review of the shared reading, the time limit and the failure rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion; it does not mean the code is done.

## Completeness

- [ ] CHK001 - Are all four reasons to ignore a shared reading (age, future time, other login, damaged or invalid figures) stated? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is it stated who may write the shared reading, and that a shared use never rewrites it? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the content of the shared reading listed, including what it must never hold? [Privacy, Spec §FR-003]

## Clarity

- [ ] CHK004 - Are the time limit, the lock wait and the share age given as numbers? [Clarity, Spec §FR-001]
- [ ] CHK005 - Are Claude Code's heading lines named exactly, so the figures-missing rule cannot widen to any text? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is "the same login" defined? [Clarity, Spec §Assumptions]

## Consistency

- [ ] CHK007 - Is the read time used by the age rule for a shared reading stated, and consistent with FR-007? [Consistency, Spec §Edge Cases]
- [ ] CHK008 - Do the retry rules agree between FR-005 and the Clarifications (which failures retry, with which waits)? [Consistency, Spec §Clarifications]

## Send safety

- [ ] CHK009 - Is it stated that an unknown reading never counts as 0% and never lets a send start? [Coverage, Spec §FR-006]
- [ ] CHK010 - Is it stated that the 100% weekly stop and the five-hour pause are unchanged? [Coverage, Spec §FR-007]
- [ ] CHK011 - Is the case where the lock wait runs out specified? [Edge Case, Spec §Clarifications]
- [ ] CHK012 - Is a half-written shared file covered? [Edge Case, Spec §Edge Cases]
