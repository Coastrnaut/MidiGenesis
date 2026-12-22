# Send Safety and Privacy Checklist: usage-reader-shared

**Purpose**: Requirements-quality review of the shared reading, the time limit and the failure rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion; it does not mean the code is done.

## Completeness

- [x] CHK001 - Are all four reasons to ignore a shared reading (age, future time, other login, damaged or invalid figures) stated? [Completeness, Spec §FR-002] — met: FR-002 (300 s, 60 s ahead, same login, valid figures) and US2 AC2 (damaged)
- [x] CHK002 - Is it stated who may write the shared reading, and that a shared use never rewrites it? [Completeness, Spec §FR-003] — met: FR-003 (only a real read or a finished reply writes); Clarifications (a shared use never rewrites)
- [x] CHK003 - Is the content of the shared reading listed, including what it must never hold? [Privacy, Spec §FR-003] — met: FR-003 lists figures, source time and source, login fingerprint, last failure; never key, token, path or account name

## Clarity

- [x] CHK004 - Are the time limit, the lock wait and the share age given as numbers? [Clarity, Spec §FR-001] — met: FR-001 (300 s, 330 s), FR-002 (300 s), FR-010 (60 s)
- [x] CHK005 - Are Claude Code's heading lines named exactly, so the figures-missing rule cannot widen to any text? [Clarity, Spec §FR-005] — met: FR-005 quotes both heading lines exactly
- [x] CHK006 - Is "the same login" defined? [Clarity, Spec §Assumptions] — met: Assumptions (the settings folder given to Claude Code, or the default one)

## Consistency

- [x] CHK007 - Is the read time used by the age rule for a shared reading stated, and consistent with FR-007? [Consistency, Spec §Edge Cases] — met: Edge Cases (the 600 s rule uses the source time) and FR-007 unchanged
- [x] CHK008 - Do the retry rules agree between FR-005 and the Clarifications (which failures retry, with which waits)? [Consistency, Spec §Clarifications] — met: FR-005 retries only figures-missing; Clarifications name the 3 s, 30 s, 60 s waits; FR-010 the 60 s hold

## Send safety

- [x] CHK009 - Is it stated that an unknown reading never counts as 0% and never lets a send start? [Coverage, Spec §FR-006] — met: FR-006 and US4
- [x] CHK010 - Is it stated that the 100% weekly stop and the five-hour pause are unchanged? [Coverage, Spec §FR-007] — met: FR-007; FR-009 adds a status other than allowed as the stop
- [x] CHK011 - Is the case where the lock wait runs out specified? [Edge Case, Spec §Clarifications] — met after the lead review: FR-001 and the lead-review session (a run whose wait ran out starts no read; the first session's answer is marked superseded)
- [x] CHK012 - Is a half-written shared file covered? [Edge Case, Spec §Edge Cases] — met: Edge Cases (never seen half-written) and FR-003 (replaced whole in one step)

## Lead review (many lanes), reviewed 2026-12-22

- [x] CHK013 - Is it stated how many tries a recorded failure costs each lane? [Coverage, Spec §FR-012] — met: FR-012 (at most one) and US6
- [x] CHK014 - Is it stated that only the turn holder reads and that a run whose wait ran out starts no read? [Coverage, Spec §FR-001, §FR-011] — met: FR-001, FR-011
- [x] CHK015 - Is it stated that a test folder can never move the real program off the machine-wide lock? [Security, Spec §FR-013] — met: FR-013 and US6 scenario 3 (named code, nothing started)
- [x] CHK016 - Are the many-lane outcomes measurable? [Measurability, Spec §SC-005, §SC-006] — met: SC-005/SC-006 give lanes, starts and tries

## Notes

- Reviewed 2026-12-22 against the widened spec (MG-3929 row, AC-1..AC-7); every item met, no spec fix needed after the widening.
