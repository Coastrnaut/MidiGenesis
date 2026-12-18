# Requirements Quality Checklist: Prompt sheet and assembly (MG-3654)

**Purpose**: Unit tests for the requirements of the prompt sheet, slots, generated parts, hashing, refusals and Create invariance
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all sheet fields named with their allowed values (id form, version, dialect, chart version, placement, texts)? [Completeness, Spec §FR-001]
- [x] CHK002 Are the built-in sheets listed by exact id@version, and is the rule for changing one (new version only) stated? [Completeness, Spec §FR-002]
- [x] CHK003 Is every allowed slot named, with the required one marked? [Completeness, Spec §FR-003]
- [x] CHK004 Is each generated part defined by its content and source (lanes, scale, metre, tuning, brief)? [Completeness, Spec §FR-004]
- [x] CHK005 Does the manifest list every hash and size the record (MG-3659) needs? [Completeness, Spec §FR-006]
- [x] CHK006 Are both inputs to `--brief` (a brief or a pool with `--number`) specified? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK007 Is the byte form of the hashed text defined (UTF-8, no BOM, LF)? [Clarity, Spec §Clarifications]
- [x] CHK008 Is "placement" defined for both values, including what system text is sent with `user`? [Clarity, Spec §FR-001, §FR-005]
- [x] CHK009 Is the metre rule quantified (steps per bar formula, compound beat, 1.5 tempo factor, groupings)? [Clarity, Spec §FR-004, §Clarifications]
- [x] CHK010 Is the tuning line rule exact (highest octave at or below E2; funk text)? [Clarity, Spec §FR-004]
- [x] CHK011 Is the way `--sheet` tells a file from a built-in id defined? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK012 Do the refusal codes in the spec match the CLI contract's exit table? [Consistency, Spec §FR-007, contracts/cli.md]
- [x] CHK013 Is the profile-to-dialect mapping consistent with the MG-3653 profiles (funk@*, industrial_metal@*)? [Consistency, Spec §FR-007]
- [x] CHK014 Is the speller the same one the brief uses, so note names agree? [Consistency, Spec §FR-004, research R3]

## Acceptance Criteria Quality

- [x] CHK015 Are golden hashes per built-in sheet a stated, measurable outcome? [Measurability, Spec §SC-001]
- [x] CHK016 Is "switching the sheet changes only sheet and assembled hashes" stated measurably? [Measurability, Spec §SC-004]
- [x] CHK017 Is the Create invariance measurable (a pinned hash for a fixed sentence)? [Measurability, Spec §FR-010, §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK018 Are refusals specified for every bad-sheet class (dialect, slot, length, schema, profile, empty user text)? [Coverage, Spec §FR-007]
- [x] CHK019 Are empty example, repeated slots, unknown metres, additive metres and imported briefs addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK020 Is the no-overwrite rule for the output folder specified with its code and exit? [Coverage, Spec §FR-009]
- [x] CHK021 Is it stated that nothing is written on any refusal? [Coverage, Spec §FR-007]

## Non-Functional, Dependencies and Assumptions

- [x] CHK022 Are the length limits (24,000 system, 400,000 user, 16 MiB files) stated, with "never truncated"? [Non-Functional, Spec §FR-007, §FR-009]
- [x] CHK023 Is the no-copied-content rule stated, with owner Q4 recorded as the open dependency? [Assumption, Spec §FR-002, §Assumptions]
- [x] CHK024 Is the no-network, no-model-call, Qt-free constraint stated? [Non-Functional, Spec §FR-011]
- [x] CHK025 Are the out-of-scope neighbours named (sending by MG-3655/3656, twists by MG-3667)? [Dependency, Spec §Assumptions]
