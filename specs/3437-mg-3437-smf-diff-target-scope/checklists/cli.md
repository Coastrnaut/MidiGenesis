# Requirements Quality Checklist: smf diff --target (MG-3437)

**Purpose**: Unit tests for the requirements of MG-3437's CLI contract
**Created**: 2026-12-18
**Ownership**: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are the option's syntax and its source contract named? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all added output fields named with their meaning? [Completeness, Spec §FR-002, contracts/smf-diff-target.md]
- [x] CHK003 - Are refusal codes listed for every bad-target case, including different ticks per quarter note? [Completeness, Spec §FR-004] -> was wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): the code has a fourth refusal, smf.scope.metre (src/midi/smf_doc.cpp:768,775; also in the contract), now named in US2/1 and FR-004, so the box holds now

## Requirement Clarity

- [x] CHK004 - Is "note change" defined precisely (which note fields, how a moved note counts)? [Clarity, Spec §FR-002, Edge Cases]
- [x] CHK005 - Is cell membership defined for notes crossing the bar range's end? [Clarity, Edge Cases]

## Requirement Consistency

- [x] CHK006 - Do the clarifications (identical/outcome unchanged) agree with FR-005? [Consistency]
- [x] CHK007 - Does the contract's refusal prefix match the spec's codes? [Consistency, contracts/smf-diff-target.md]

## Acceptance Criteria Quality

- [x] CHK008 - Are the fixtures for 0 and >0 described so they can be reproduced? [Measurability, Spec §US1]

## Scenario Coverage

- [x] CHK009 - Is the "other track, same bars" planted case covered? [Coverage, Spec §US1 scenario 3]

## Dependencies & Assumptions

- [x] CHK010 - Is it stated that no Music score, metric or chart number changes? [Assumption]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
