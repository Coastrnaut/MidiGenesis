# Post-step Requirements Quality Checklist: Song factory post-step (MG-3657)

**Purpose**: Unit tests for the requirements of the post-step (completeness, clarity, consistency, guard coverage, events,
offline rules)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Are the inputs of the post-step (reply, dialect, song folder, number, kind, parent attempt) all named? [Completeness, Spec §FR-001, §FR-003, Clarifications]
- [x] CHK002 - Is every old judge check either listed as a guard with a code or recorded as dropped with a reason? [Completeness, Spec §FR-006, §FR-007, research R3]
- [x] CHK003 - Are the files of an attempt folder and the fields of the post record listed? [Completeness, Spec §FR-004, data-model]
- [x] CHK004 - Are the fields of an event (kind, attempt, author, reason, files with before/after, times, chain, rule) listed? [Completeness, Spec §FR-005]
- [x] CHK005 - Are the accept outcomes for scratch, missing, mismatched, not strict and strict pass all defined? [Completeness, Spec §FR-009]
- [x] CHK006 - Is the derivation of the song state from events and overrides defined? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 - Is every guard threshold given as a number per profile rather than a word like "too many"? [Clarity, Spec §FR-006, research R3]
- [x] CHK008 - Is "a stop" defined without the old builder's stop list? [Clarity, Spec §FR-006, research R2]
- [x] CHK009 - Is the chart text taken from a reply defined (whole reply or between BEGIN CHART and END CHART)? [Clarity, Spec §FR-001]
- [x] CHK010 - Are the author forms defined? [Clarity, Spec §FR-005]
- [x] CHK011 - Is "EST" defined as a fixed offset? [Clarity, Clarifications]
- [x] CHK012 - Are the likeness thresholds and what is compared (riff, hook) stated? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK013 - Do the event kinds agree between spec FR-005, the data model and the CLI contract (post carries the attempt kind)? [Consistency]
- [x] CHK014 - Do the exit codes agree between FR-012 and the contract? [Consistency, Spec §FR-012, contracts]
- [x] CHK015 - Does the read-back "never holds" rule agree with the stuck-note hold (8 bars as a guard, 4 bars as read-back)? [Consistency, Spec §FR-006, §FR-007]
- [x] CHK016 - Is coverage evidence-only, consistent with MG-3647 (a receipt never changes a verdict)? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK017 - Is the MIDI equality with midi-export stated as byte-for-byte? [Measurability, Spec §SC-001]
- [x] CHK018 - Does every guard and read-back metric require one planted fail and one planted pass? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are empty, prose-only and nothing-built replies covered? [Edge Case, Spec Edge Cases]
- [x] CHK020 - Are concurrent post-steps on one song covered? [Edge Case, Clarifications]
- [x] CHK021 - Are a hand edit with no event, a changed event line and an unreadable catalogue covered? [Exception Flow, Spec §FR-011, Edge Cases]
- [x] CHK022 - Is it stated that an override applies to one attempt only? [Coverage, Clarifications]

## Non-Functional, Privacy and Offline

- [x] CHK023 - Is it stated that the post-step makes no model call, no network connection and starts no program (no resend possible)? [Non-Functional, Spec §FR-012]
- [x] CHK024 - Is the never-overwrite rule stated for attempt folders and files? [Non-Functional, Spec §FR-003, SC-005]
- [x] CHK025 - Is the holdout guard on paths stated? [Privacy, Spec Edge Cases]
- [x] CHK026 - Is the Qt-free rule for judge, likeness, events and checker stated? [Constitution, Spec §FR-012]

## Dependencies and Assumptions

- [x] CHK027 - Is the dependency on MG-3652's binding format and MG-3659's record stated, with the divergence? [Dependency, Spec Assumptions, research R5, R7]
- [x] CHK028 - Is the assumption that the judge reads the product score (not a re-read MIDI) stated? [Assumption, Spec Assumptions, research R1]

## Lead message 15:5x (Music F-1..F-10, safety review)

- [x] CHK029 - Is the Python/C++ scope split explicit (heavy checks C++, accept.py and coverage.py stay the independent tools, read not started)? [Consistency, Spec §FR-013]
- [x] CHK030 - Is every input and output of the post-step named by sha256, including caller pins? [Completeness, Spec §FR-014]
- [x] CHK031 - Is the hand-repair rule with an owner-order reference stated, with what happens without one? [Completeness, Spec §FR-015]
- [x] CHK032 - Is the credit flag stated as none until the binding? [Clarity, Spec §FR-016]
- [x] CHK033 - Is the holdout guard stated for every path including the catalogue? [Coverage, Spec §FR-017]
- [x] CHK034 - Do the guards and receipts name the delivered MIDI bytes they were measured on? [Consistency, Spec §FR-014]

## Notes

- Review 2026-12-17: CHK013 failed first (join/repair were event kinds in FR-005 but attempts are made by the post-step);
  FR-005 and the data model now say the post event carries the attempt kind. CHK002 failed first (the three-hands remark
  was missing); FR-006 now lists `factory.judge.three_hands`. The contract's `--file PATH:BEFORE:AFTER` became
  `--file PATH` (colon clash with Windows paths; hashes are read, not typed).
- `/speckit-implement` reads checklist state but does not modify markers.
