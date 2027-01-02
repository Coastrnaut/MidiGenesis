# Recovery Requirements Quality Checklist: name the kept replies and the cost of a rerun (MG-4885)

**Purpose**: Unit tests for the requirements of MG-4885 (money, no resend, wording, kept files, the MG-1373 FR-007 boundary)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: this checklist belongs to the outside reviewer. `[x]` means the reviewer judged the requirement quality met; it does
not mean the work is built. `/speckit-implement` reads these boxes and never changes them.

## Requirement Completeness

- [ ] CHK001 Are all three ways of ending up without an adopted reply (no receipt, a refused receipt, an unsaved receipt) named as cases that get the new next action? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the content of `kept_files` fully defined: which names, in which order, and when the list is empty or absent? [Completeness, Spec §FR-002, Data model]
- [ ] CHK003 Are requirements given for status before any runner took the folder, not only for the recovery note? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the treatment of a note written before this feature (old words, no `kept_files`) specified? [Gap, Research R4]

## Requirement Clarity

- [ ] CHK005 Is "kept reply file" defined so that a reader can tell for each file of an attempt folder whether it counts? [Clarity, Spec §Words, Clarifications]
- [ ] CHK006 Is the order of the three sentences stated exactly, so that the kept files always come before the rerun advice? [Clarity, Spec §FR-001, US1-1]
- [ ] CHK007 Is "can be read" defined for a kept file, including a file that disappears between the look and the read? [Clarity, Spec §Edge Cases]
- [ ] CHK008 Are the exact default words given for every sentence, including the cell number placeholder? [Clarity, Spec §Visible wording, Contract]

## Requirement Consistency

- [ ] CHK009 Is the statement of what changes for folders without a receipt consistent with MG-1373 FR-007 (outcome, state, class, code, spend, no adoption, no send unchanged)? [Consistency, Spec §FR-004, Clarifications]
- [ ] CHK010 Are the words consistent with MG-4725's "Visible wording" table, and is it stated which feature owns them? [Consistency, Spec §FR-005, Dependencies]
- [ ] CHK011 Is the refused-receipt case consistent between the Edge Cases section and FR-001 (same sentences, reason kept in `receipt_refused`)? [Consistency, Spec §Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK012 Can SC-001 ("every kept file named before the rerun advice, 0 extra sends") be objectively measured in the drill? [Measurability, Spec §SC-001]
- [ ] CHK013 Is SC-004 ("0 changed outcomes") tied to named fields that a test compares before and after? [Measurability, Spec §SC-004]
- [ ] CHK014 Does every acceptance point in the Traceability table name a test and a plant that turns it red? [Traceability, Spec §Traceability]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is the "no kept text" case required to name no file at all, and is that measurable? [Coverage, Spec §US2, SC-002]
- [ ] CHK016 Are gaps in `reply-N.txt` numbering and a lone `reply.txt` both covered? [Edge Case, Spec §Edge Cases, US1-2]
- [ ] CHK017 Is the live-runner case excluded explicitly, so no note or new words appear while a runner sends? [Coverage, Spec §Edge Cases]
- [ ] CHK018 Is the adopted case (a receipt that checks out) explicitly left unchanged? [Coverage, Spec §Edge Cases]

## Money, Privacy and No Resend

- [ ] CHK019 Do the requirements say that a rerun is a new send that can be charged, in every rerun advice of such a song? [Completeness, Spec §SC-003, Visible wording]
- [ ] CHK020 Is it stated that nothing is sent, resent or retried and no route, provider or key is switched by this change? [Completeness, Spec §FR-004]
- [ ] CHK021 Is it stated that the note names file names only and never reply text? [Gap, Plan §Constitution Check VII]
- [ ] CHK022 Is the owner-pending status of the new words recorded, with the one place where the owner's answer changes them? [Assumption, Spec §Status, FR-005]

## Dependencies and Assumptions

- [ ] CHK023 Is the assumption that the Run page and `factory status` show the note's next action unchanged stated and checkable? [Assumption, Spec §Assumptions]
- [ ] CHK024 Is the order of landing with MG-4725 (which may replace the words later) stated so that neither feature undoes the other? [Dependency, Spec §Dependencies]

## Notes

- Left unticked for the outside judge (builder rules 2026-12-25).
