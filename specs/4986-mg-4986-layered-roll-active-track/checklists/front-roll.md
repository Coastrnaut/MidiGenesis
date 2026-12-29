# Front roll Checklist: Track commands use the active track of the roll in front

**Purpose**: Requirements-quality review: the roll in front, the six commands, no track, sameness in the single-track tab, plants
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/front-roll-track.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the item met; the author ticks none (lead's instruction).

## Requirement Completeness

- [x] CHK001 - Are all six commands named, each with the result that shows which track it used? [Completeness, Spec §FR-002, US1]
- [x] CHK002 - Are the uses of the single-track roll's track that stay as they are (transport status line, key audition, session view) listed with a reason? [Completeness, Spec Edge Cases]
- [x] CHK003 - Is the moment the track is read (when the command starts) stated for the commands that open dialogs? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is "the roll in front" defined for both roll tabs, another tab, and a window without the tabs? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK005 - Is "the same result as today" for the single-track tab stated so that it can be compared (status texts, proposals, dialog presets)? [Clarity, Spec §FR-003, Contract §4]

## Requirement Consistency

- [x] CHK006 - Do FR-004 (no fallback) and the Clarifications' "roll tab shown last" rule agree when the last roll tab has no active track? [Consistency]
- [x] CHK007 - Do the Background's line numbers and the plan's call sites name the same six places? [Consistency, Plan Design §3]

## Acceptance Criteria Quality

- [x] CHK008 - Does each of the six plants name the one case it turns red? [Measurability, Spec §FR-006, SC-003]
- [x] CHK009 - Is "made active only through the layered roll" stated so the test cannot pass by both rolls agreeing? [Measurability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK010 - Is the no-track case covered for each command, with its existing text? [Edge Case, Spec Edge Cases]
- [x] CHK011 - Is a locked active track in the layered roll covered for Record arm? [Edge Case, Spec Edge Cases]
- [x] CHK012 - Is arming followed by a tab or track change covered? [Coverage, Clarifications]

## Non-Functional and Dependencies

- [x] CHK013 - Is it stated that consent, proposal and no-resend rules of Regenerate and the extension command are unchanged? [Assumption, Plan Constitution Check]
- [x] CHK014 - Is the order after MG-4489 and MG-4519 stated, with the files they share? [Dependency, Spec Edge Cases]
- [x] CHK015 - Is "no new text" stated so converge can mark no owner wording? [Completeness, Spec §FR-005]

## Notes

- `/speckit-implement` reads this file's state; it does not change the markers.
- CHK001, CHK003 to CHK009, CHK011 to CHK013 and CHK015 ticked by hand from the outside reader's `closeout/boxes-gate12.md`
  (read at 6ce317f03b). CHK002, CHK010 and CHK014 stay open (not met).
- CHK002, CHK010 and CHK014 ticked by hand from the outside reader's `closeout/converge-small-g14.md` (read at df291d4928), after the
  text was corrected.
