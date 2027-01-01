# Kept Reply Checklist: A paid AI reply that cannot be used is kept and shown

**Purpose**: requirements quality of keeping, saving, privacy and closing
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer judged the requirement text to be good enough. It says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Are all three failures of the ledger (refused, not saved, not applied) named with what the person can then do? [Completeness, Spec §FR-002]
  - FR-002 names the three, with show and copy; scenarios 1.1 to 1.3.
- [x] CHK002 Is it defined for both connections who writes the file and when? [Completeness, Spec §FR-001]
  - FR-001: before anything checks the reply, and what the panel says when it can't be written; FR-006 says where for each connection.
- [x] CHK003 Is every moment listed at which the only copy could be lost? [Completeness, Spec §FR-004]
  - FR-004: closing the window, closing the studio and the next send. Research D4: a window holds one song for its life, so there is no third moment; a crash is under Edge Cases.
- [x] CHK004 Is it said what happens when deleting the file fails? [Gap]
  - Was missing. Added to FR-007.

## Requirement Clarity

- [x] CHK005 Is "saved in full" defined, so that a redacted file is not mistaken for the whole reply? [Clarity, Spec §FR-003]
  - Was only in the clarifications. Added to FR-003: equal byte for byte.
- [x] CHK006 Is "the place" limited to values that a person can act on? [Clarity, Spec §FR-003]
  - A file path, or 'only in this window'.
- [x] CHK007 Is the default answer of the question given? [Clarity, Spec §FR-004]
  - FR-004: the default keeps the text.

## Requirement Consistency

- [x] CHK008 Do the rules for the Claude API files and for the Claude Code files agree with MG-3588 FR-016? [Consistency, Spec §FR-006]
  - FR-006 leaves the Claude Code files as MG-3588 defines them; the file of a Claude API reply is MG-5231's, as it came.
- [x] CHK009 Is deleting consistent with the need to keep call records for the budget? [Consistency, Spec §FR-007]
  - FR-007: the call record stays; clarification 5.
- [x] CHK010 Do the requirements agree with the rule that nothing is sent again by itself? [Consistency, Spec §FR-005]
  - FR-005 and SC-002: asked exactly once.

## Acceptance Criteria Quality

- [x] CHK011 Can "still available" be measured without judgement? [Measurability, Spec §SC-001]
  - SC-001: the text that can be copied equals the reply, character for character.
- [x] CHK012 Is there a criterion that fails for a panel that forgets the text? [Measurability, Spec §SC-005]
  - SC-005, planted fault 1 of the quickstart.

## Scenario and Edge Case Coverage

- [x] CHK013 Are a failed call with text, a cancelled call and a deliberate discard told apart? [Coverage, Spec §Edge Cases]
  - Edge Cases 1 to 3.
- [x] CHK014 Is it defined what the next reply does to an earlier kept one? [Edge Case, Spec §Edge Cases]
  - Edge Cases 5 and FR-004.
- [x] CHK015 Is a result that no store can take before Apply covered? [Coverage, Spec §1.2]
  - Scenario 1.2; research D3 row 3 names the case that is silent today.

## Dependencies and Assumptions

- [x] CHK016 Is the brief part of the same panel explicitly in or out? [Assumption, Spec §Assumptions]
  - Assumptions, first point: in, with MG-4260 for the how.
- [x] CHK017 Is it stated how long saved replies stay? [Assumption, Spec §Assumptions]
  - Assumptions, last point: no end date, deleted by the person.
- [x] CHK018 - Which public page names this behaviour, and does it change with this feature? [Completeness, Gap] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): amendments/001.md:186-187 names ai-composer.md and privacy-security.md, both say it (note: contracts/kept-reply.md keeps the old question words that MG-4260 FR-016 replaced)

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
