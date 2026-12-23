# Requirements Quality Checklist: A setting that leaves a part without notes is named

**Purpose**: Unit tests for the requirements of MG-4183 (named cells, rest cases, unchanged notes, shared text)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the item met. Boxes are left open by the author.

## Requirement Completeness

- [ ] CHK001 Are all settings that can silence an engine cell listed, with which surfaces can name each? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the full text of the note (message, hint, path, line) specified for each setting? [Completeness, Spec §Clarifications]
- [ ] CHK003 Are all rest cases that must not be named listed? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "part" defined (track in a section, not the whole track)? [Clarity, Spec §Assumptions]
- [ ] CHK005 Is "the engine wrote notes" defined at the moment it is counted (after the cut to the section, before thinning)? [Clarity, Spec §FR-001]
- [ ] CHK006 Is the severity stated, with why it leaves the exit code as today? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 Do FR-001 and FR-002 agree on one note per cell when both surfaces see a DENSITY 0 cell? [Consistency, Spec §Clarifications]
- [ ] CHK008 Are the rest cases of US3 and FR-004 the same list? [Consistency, Spec §US3, §FR-004]

## Acceptance Criteria Quality

- [ ] CHK009 Is "MIDI bytes unchanged" tied to a reference that does not come from the changed build? [Measurability, Spec §SC-002]
- [ ] CHK010 Is the planted fault for AC-1 named with what it does? [Measurability, Spec §US1 scenario 4]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are THEME, PHRASE and anchor cells covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is a DENSITY above 0 that still keeps no note covered for both surfaces? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Are drums and percussion covered? [Coverage, Spec §Edge Cases]

## Non-Functional and Dependencies

- [ ] CHK014 Are the registry, census and catalog of diagnostic codes named as what changes beside the note? [Dependency, Plan]
- [ ] CHK015 Is the limit "no change to the song sheet or the AI prompt" stated? [Assumption, Spec §Assumptions]
- [ ] CHK016 Is it stated that the MCP tool and the studio need no change of shape? [Consistency, Spec §FR-005]

## Notes

- Author's reading (boxes left open, 2026-12-22): CHK005 was not met; FR-001 now says when the engine notes are counted.
  CHK008 was not met (US3 lacked the cells without an engine); US3 now lists them. CHK009 is met by research.md (sha from the try build without this change) and SC-002 now names it.
