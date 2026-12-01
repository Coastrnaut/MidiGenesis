# First-run accessibility Requirements Quality Checklist: MG-539

**Purpose**: Reviewer check of the requirements for the keyboard-only, audio-optional first-song journey
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Items are left unchecked for the lead (worktree agent rules). Defaults used for the
checklist intent (no interaction available): depth Standard, audience reviewer, focus keyboard journey and audio
independence.

## Requirement Completeness

- [x] CHK001 - Is every step of the acceptance journey (describe, create, save) tied to a named keyboard path? [Completeness, Spec §FR-001, §FR-002, §FR-005]
- [x] CHK002 - Is the definition of "first run" stated so that the initial-focus requirement is testable? [Clarity, Spec §Clarifications]
- [x] CHK003 - Are both save destinations (attached song workspace, unattached file) covered by requirements? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the contents of the keyboard guide (which steps, which keys) specified? [Completeness, Spec §FR-006]
- [x] CHK005 - Is it specified that the guide never names an unbound key combination? [Consistency, Spec §FR-006, §SC-003]

## Requirement Clarity

- [x] CHK006 - Is "playback cannot start" defined by an observable condition? [Clarity, Spec §Clarifications, §FR-004]
- [x] CHK007 - Is the create key combination named and its scope (description field only) stated? [Clarity, Spec §FR-002]
- [x] CHK008 - Is "no keyboard trap" for the multi-line description expressed as a testable rule? [Clarity, Spec §FR-002]

## Scenario Coverage

- [x] CHK009 - Are alternate flows (Listen chosen, Listen skipped) both specified? [Coverage, Spec §US2]
- [x] CHK010 - Are exception flows (empty description, busy, cancelled save dialog, failed save) specified with their visible text? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the non-first-run case (stored workspace) specified so focus is not forced? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the classic shell explicitly scoped out with a pointer to its keyboard path? [Scope, Spec §Non-goals]

## Invariants, Durability and Human Control

- [x] CHK013 - Do requirements state that the keyboard path uses the same commands, locks and confirmations as the pointer path? [Consistency, Spec §FR-009]
- [x] CHK014 - Is the "one change / one committed version" rule for a created song carried over from MG-394? [Consistency, Spec §FR-009]
- [x] CHK015 - Is it stated that nothing is saved or composed without the person's command? [Human control, Spec §FR-005, §Constitution]

## Non-Functional, Privacy and Evidence

- [x] CHK016 - Is offline operation (no network object, no provider) a measurable requirement? [Measurability, Spec §FR-008, §SC-004]
- [x] CHK017 - Is "zero pointer events" measurable in the automated evidence? [Measurability, Spec §NFR-001, §SC-001]
- [x] CHK018 - Is it explicit that the automated journey is not an owner or Narrator result, and that W7 stays pending? [Evidence honesty, Spec §Clarifications, §Non-goals]
- [x] CHK019 - Is prior regression coverage (MG-394 three primary actions with a pointer) preserved by a requirement? [Regression, Spec §NFR-003]
- [x] CHK020 - Is the test seam limited to the save dialog so the production save path stays under test? [Assumption, Spec §Clarifications]

## Notes

- Gap resolved during this run: FR-009 (same commands, locks and confirmations; one change per created song) was added
  to the spec.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; Narrator, high-contrast, FastPass and owner keyboard passes stay owner-pending
