# Privacy and Provider Requirements Checklist: MG-3474 redaction parity surfaces

**Purpose**: Unit tests for the requirements of one redaction result on three surfaces
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are the three surfaces each defined in plain words? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Are the kinds of planted values listed (key, e-mail, path, personal term)? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the part of each surface compared with the shared result named? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are the registered study templates named by path? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 - Is "the same redaction result" defined as byte equality under one policy? [Clarity, Spec §FR-001, §FR-003]
- [x] CHK006 - Is "leaks" defined (the value appears byte for byte)? [Clarity, Gap]
- [x] CHK007 - Is the long-input size and bound quantified (1 MiB, 2 seconds)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 - Is byte identity with today's redaction consistent with keeping stored transcripts and hashes valid? [Consistency, Spec §FR-001]
- [x] CHK009 - Do the three CTest names map one to one to the four ACs? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK010 - Is the planted skipping surface and its naming stated as a pass condition? [Acceptance Criteria, Spec §US1/AC2]
- [x] CHK011 - Are the success criteria countable? [Measurability, Spec §SC-001..SC-004]

## Privacy and Provider Rules

- [x] CHK012 - Does the spec require fake values built at run time, never a full key literal? [Coverage, Spec §FR-004]
- [x] CHK013 - Does the spec state that no provider is called and nothing is sent? [Coverage, Spec §Assumptions]
- [x] CHK014 - Is the Debug-build exception for the bound justified? [Assumption, Spec §Assumptions]
- [x] CHK015 - Does the spec require the test to write only into its temporary folder? [Coverage, Spec §FR-006]
- [x] CHK016 - Is "shared helpers, not copied" turned into a checkable rule? [Measurability, Spec §FR-007, §Clarifications]
- [x] CHK017 - Is the studio window's transcript viewer out of scope and stated? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
