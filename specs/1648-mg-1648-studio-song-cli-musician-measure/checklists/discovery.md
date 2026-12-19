# Discovery Rules Checklist: motif discovery

**Purpose**: review the requirement wording for literal matching, the ostinato rule, overlap and longest-figure handling,
refusals and the read-only promise before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement wording to meet the item; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 Is "literal repeat" defined by named properties (pitch, onset offset, duration)? [Clarity, Spec §FR-002]
- [x] CHK002 Is the figure length range stated as numbers (4 to 8 notes)? [Clarity, Spec §FR-002]
- [x] CHK003 Is "melody line" of a part defined (highest note at each start)? [Clarity, Spec §FR-002]
- [x] CHK004 Is "back to back" defined (each place starts on the note right after the previous place)? [Clarity, Spec §FR-004]
- [x] CHK005 Is the ostinato threshold a number (three or more places)? [Clarity, Spec §FR-004]
- [x] CHK006 Is `tagged` defined for a place and for a motif? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK007 Do the A A edge case and the ostinato threshold agree (two back to back is a motif)? [Consistency, Spec §Edge Cases, §FR-004]
- [x] CHK008 Do acceptance scenario 2 and the clarification on places inside a run say the same thing? [Consistency, Spec §US1, §Clarifications]
- [x] CHK009 Does the tagged-ostinato rule agree with FR-004 (an ostinato is never a motif)? [Consistency, Spec §Clarifications]
- [x] CHK010 Are figures compared within one part in every section (no cross-part matches)? [Consistency, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the transposed or re-timed second statement covered with an expected result? [Coverage, Spec §US1 scenario 3, §SC-003]
- [x] CHK012 Is a part shorter than the shortest figure covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the longest-figure-wins rule stated for nested repeats? [Edge Case, Spec §FR-005]
- [x] CHK014 Are drum and percussion parts explicitly excluded? [Coverage, Spec §Edge Cases]
- [x] CHK015 Are refusals (missing or unpitched track, unknown parameter) given codes and exit values? [Exception Flow, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK016 Are the success criteria counts (2 of 2 places, 0 motifs in the run, one ostinato) checkable on a planted song? [Measurability, Spec §SC-001..003]
- [x] CHK017 Does the acceptance test name match the ledger acceptance (`backlog.cap_0234.ac01_untagged_motif_found_ostinato_not`)? [Traceability, Spec §Input]

## Non-Functional

- [x] CHK018 Is the read-only, offline, deterministic promise stated? [Completeness, Spec §FR-006]
- [x] CHK019 Is a size expectation written down? [Gap resolved, Spec §Assumptions]
- [x] CHK020 Is the "description, not a judgement" limit stated? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-18: CHK006 failed (motif-level `tagged` undefined) and CHK008 was loose ("places all lie inside");
  both fixed in spec.md. CHK019 failed (no size expectation); an assumption was added.
