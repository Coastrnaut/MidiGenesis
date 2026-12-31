# Cancel Stop Requirements Checklist (MG-3028)

**Purpose**: Unit tests for the requirements of the cancel stop record
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Cancel semantics

- [ ] CHK001 - Is it defined when the cancel takes effect (before the next part) and what happens to a part already in flight? [Clarity, Spec §FR-001, Edge Cases] (opened on 2026-12-31: FR-001 was changed: a sent part finishes with its repairs, one thread asks)
- [ ] CHK002 - Is it defined how the caller requests a cancel, and that callers not asking keep today's behaviour? [Completeness, Clarifications] (opened on 2026-12-31: the way in was added: the key of the command and the cancel of the tool)
- [ ] CHK003 - Is the cancel during the review stage (every part already written) addressed? [Edge Case, Spec §Edge Cases, FR-004] (opened on 2026-12-31: the outside reading found the edge case and FR-006 in contradiction; both texts are new and need a reader)
- [x] CHK004 - Is the order of the cancel and time-limit checks, and the record when both refuse parts, defined? [Consistency, Spec §Edge Cases]

## Playable and missing

- [ ] CHK005 - Is "last playable section" defined by a stated completeness rule and its absence case? [Clarity, Spec §FR-003, US1] (opened on 2026-12-31: story 1 and the edge case about an earlier section with a gap were changed)
- [ ] CHK006 - Is "missing coverage" defined (which parts, which fields, which order)? [Clarity, Spec §FR-003, Clarifications] (opened on 2026-12-31: a part with nothing to write is now excluded, and so are parts not asked for after a declined request)
- [ ] CHK007 - Is it stated how parts refused for other reasons are treated? [Consistency, Clarifications] (opened on 2026-12-31: the case of a declined request was added to FR-003)

## Invariance and safety

- [x] CHK008 - Is byte-identity required for reports without a cancel, time stops included? [Completeness, Spec §FR-005]
- [ ] CHK009 - Is "nothing is resent" and "main never changes" stated? [Completeness, Spec §FR-004, Edge Cases] (opened on 2026-12-31: FR-004 was changed, and the rule for repairs of a sent part is newer than the tick)
- [ ] CHK010 - Is the review-skip note after a cancel defined? [Clarity, Spec §FR-004] (opened on 2026-12-31: FR-004 was changed: a cancel during the review has a note of its own)

## Acceptance criteria

- [x] CHK011 - Does each half of the sentence have a planted false record the oracle must reject? [Measurability, Spec §SC-003]
- [ ] CHK012 - Are the planted scenario's sections and parts named so the expected record is fixed? [Measurability, Spec §SC-001] (opened on 2026-12-31: SC-001 named sections 1 to 3, but the test computes the sections; the text now says what the test does and needs a reader)

## Added on 2026-12-31 after clarify and plan (for an independent reader)

- [ ] CHK013 - Is it said how a person cancels in the command and in the tool, and that the studio has no such compose? [Completeness, Clarifications, Spec §FR-006]
- [ ] CHK014 - Is the second press of the key defined, with what the person then doesn't get? [Clarity, Clarifications]
- [ ] CHK015 - Is it said what the answer must name after a cancel, and that it can't read as a whole song? [Completeness, Spec §FR-006]
- [ ] CHK016 - Is the case defined in which only the review was cancelled? [Edge Case, Clarifications]
- [ ] CHK017 - Are other messages of the client during a compose covered, and a cancel for another request? [Coverage, Spec §FR-006]
- [ ] CHK018 - Is the deviation from the protocol's recommendation (no answer to a cancelled request) stated with its reason? [Consistency, Clarifications]
- [ ] CHK019 - Is a failed stage kept apart from a cancel, with what is named then? [Clarity, Spec §FR-007]
- [ ] CHK020 - Is it required that nothing is sent twice after a kill and a reopen? [Recovery, Spec §FR-008]
- [ ] CHK021 - Are plan, research and spec agreed on whether a part already sent may still be repaired? [Consistency, Spec §FR-001, Research R1]
