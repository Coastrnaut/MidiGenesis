# Requirements Quality Checklist: chosen section context

**Purpose**: review of the section-context requirements before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Completeness

- [x] CHK001 Is the way a section is named in a request defined unambiguously (numbering base, uniqueness)? [Spec §FR-001, §Clarifications]
- [x] CHK002 Is it defined which side (before or after) a chosen section replaces, for every position of the section? [Spec §FR-002]
- [x] CHK003 Are all the parts of the context read from the section listed (notes, chords, own note, motif line)? [Spec §FR-003]
- [x] CHK004 Is the report content for a chosen section stated? [Spec §FR-006]

## Exception flows

- [x] CHK005 Are refusals defined for an out-of-range, zero-bar and overlapping section, with the message content? [Spec §FR-004]
- [x] CHK006 Is the use without the context arm defined? [Spec §US2/AC3]
- [x] CHK007 Is the empty-section case defined? [Spec §Edge Cases]

## Consistency and measurability

- [x] CHK008 Is byte identity without a chosen section stated as a requirement and backed by a measurable criterion? [Spec §FR-005, §SC-002]
- [x] CHK009 Is the planted fault named so the test can be shown to catch the one-bar behaviour? [Spec §SC-003]
- [x] CHK010 Is the scope boundary (core only, routes a follow-up) stated? [Spec §Assumptions]
