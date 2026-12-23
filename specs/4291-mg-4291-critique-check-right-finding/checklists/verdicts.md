# Verdicts Checklist: The critique check compares a sentence with the right finding (MG-4291)

**Purpose**: is it written clearly which finding a sentence is compared with, which label follows, who uses the check and what stays as recorded?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them. `/speckit-implement` reads the boxes and does not change them.

## Requirement Completeness

- [x] CHK001 Is it stated what a finding must keep so that its place can be compared? [Completeness, Spec §FR-001] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK002 Is a label with its reason given for each result of the comparison: right, wrong place, wrong value? [Completeness, Spec §FR-003, §FR-004] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK003 Are all places named that use the check? [Completeness, Spec §FR-010] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-013] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Clarity

- [x] CHK005 Is it clear whether bars must be equal or may lie inside? [Clarity, Spec §FR-002, §Clarifications] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK006 Is "in a section" defined, also for a finding across two sections? [Clarity, Spec §FR-005, §Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK007 Is it clear when the name of a track counts and when it does not? [Clarity, Spec §FR-006, §Clarifications] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK008 Is it said what "true" means here, and what it does not mean? [Clarity, Spec §Assumptions] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Consistency

- [x] CHK009 Do "choose by place" and "supported when one value fits" agree when several findings share a place? [Consistency, Spec §FR-002, §FR-003] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK010 Does the rule for facts without bars agree with the promise that the frozen set keeps its labels? [Consistency, Spec §FR-007, §FR-012] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be counted? [Measurability, Spec §SC-001..004] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK012 Is it stated which count is repeated by research and which one the test suite makes? [Measurability, Spec §SC-001] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Scenario and Edge Case Coverage

- [x] CHK013 Are two findings of one measure in one section, one finding across two sections and two tracks over the same bars covered? [Coverage, Spec §Story 1] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK014 Is a wrong place inside the right section covered? [Coverage, Spec §Story 2] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK015 Are a song without sections, sections with one name and a sentence with section and bars covered? [Coverage, Spec §Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK016 Is it specified that printed facts can be given back with the same labels? [Coverage, Spec §FR-008, §Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Dependencies and Assumptions

- [x] CHK017 Is it written what happens to stored critiques and recorded results? [Assumption, Spec §FR-011] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK018 Is it written that a right value for a bar without a finding is unsupported, and can by chance be called a wrong place? [Assumption, Spec §Assumptions] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK020 Is it unambiguous when a sentence is wrong and when it only cannot be confirmed? [Clarity, Spec §FR-004, §FR-015] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK019 Is it written which reports name a version, and what a missing version means? [Clarity, Spec §FR-014] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
