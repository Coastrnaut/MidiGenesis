# Notice Refresh Requirements Checklist: The privacy notice shows when it is out of date

**Purpose**: Requirements-quality review of the out-of-date mark, line names, Refresh notice, alert once, timing and the
no-outbound rules of MG-3942
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is the mark's exact wording specified for one and for several changed lines? [Completeness, Spec §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK002 - Is a plain name specified for every line id the core can report, including ids without a fixed name? [Completeness, Spec §FR-003] (reader ae11, 2026-12-23: right)
- [x] CHK003 - Is what Refresh notice does specified (rebuild from the current choices, show, clear the mark)? [Completeness, Spec §FR-005] (reader ae11, 2026-12-23: right)
- [x] CHK004 - Are all three moments of the check specified (shown, every 2 s while visible, on request)? [Completeness, Spec §FR-001] (reader ae11, 2026-12-23: right)
- [x] CHK005 - Is the alert wording and its politeness level specified? [Completeness, Spec §FR-007] (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK006 - Is it clear that the notice text stays unchanged while marked, until the person refreshes? [Clarity, Spec §FR-004] (reader ae11, 2026-12-23: right)
- [x] CHK007 - Is "once" for the alert defined, including when a later out-of-date state is announced again? [Clarity, Spec §FR-007] (reader ae11, 2026-12-23: right)
- [x] CHK008 - Is it clear which changes can mark the notice and which rebuild it at once (the page's own settings)? [Clarity, Spec §Clarifications, §FR-006] (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK009 - Do the spec, data model and contract give the same mark text, names, button and states? [Consistency, data-model.md, contracts/notice-refresh.md] (reader ae11, 2026-12-23: right)
- [x] CHK010 - Are the planted changes of the success criteria ones that can really happen outside the page (not the destination, which only the page changes)? [Consistency, Spec §SC-001, §US1-3] (reader ae11, 2026-12-23: right)

## Scenario and Edge Case Coverage

- [x] CHK011 - Is the case of a change made and then undone without a refresh covered? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK012 - Is the hidden-page case covered (no timed check while hidden)? [Edge Case, Spec §Edge Cases, §FR-001] (reader ae11, 2026-12-23: right)
- [x] CHK013 - Is refreshing a notice that is already current covered? [Coverage, Spec §US2-2] (reader ae11, 2026-12-23: right)

## Non-Functional (No Outbound, Accessibility, Timing)

- [x] CHK014 - Is it stated that the check and the refresh make no connection, start no detection or key test and read no credential? [Privacy, Spec §FR-008, §SC-003] (reader ae11, 2026-12-23: right)
- [x] CHK015 - Is it stated that the mark blocks and starts nothing? [Safety, Spec §FR-010] (reader ae11, 2026-12-23: right)
- [x] CHK016 - Are the mark's accessible name and the button's keyboard reach specified? [Accessibility, Spec §FR-009] (reader ae11, 2026-12-23: right)
- [x] CHK017 - Is the cost of one check bounded with a number? [Performance, Spec §SC-006] (reader ae11, 2026-12-23: right)

## Dependencies and Assumptions

- [x] CHK018 - Is the scope limited to the AI settings notice with the reason other consent texts are out of scope, and the core used unchanged? [Assumption, Spec §Assumptions] (reader ae11, 2026-12-23: right)

## Notes

- Reviewed 2026-12-22 against spec, plan, data model and contract. Fixes made during review: FR-007 now says a later
  out-of-date state is announced again after the notice was current (CHK007); SC-006 bounds one check at 10 ms (CHK017);
  the third planted change became the context size limit (CHK010, fixed in the plan step).
