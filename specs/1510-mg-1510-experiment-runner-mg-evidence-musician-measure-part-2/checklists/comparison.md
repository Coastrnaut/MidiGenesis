# Requirements Quality Checklist: Fair and clear comparison

**Purpose**: Review of the written requirements before tasks
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

A tick means that the requirement is written well enough. It says nothing about the code. Reviewed by the feature agent, as
the project rules ask, right after the list was written; the note after each item gives the reason.

## Requirement Completeness

- [x] CHK001 - Are the families that count named, and the ones left out? [Completeness, Spec §Clarifications]
  - Progression, tonal, graph; voicing and accompaniment out.
- [x] CHK002 - Is the content of the report listed per method? [Completeness, Spec §FR-004]
  - Yes; "chords per bar" was vague and now says which notes.

## Requirement Clarity

- [x] CHK003 - Is the fit defined so that two people get the same number? [Clarity, Spec §FR-003]
  - Share of sounding time on chord notes, any octave.
- [x] CHK004 - Is it stated how equal fits are decided? [Clarity, Spec §FR-002]
  - Lower seed.

## Requirement Consistency

- [x] CHK005 - Do the report and the spec both say that the methods do not read the melody? [Consistency, Spec §FR-007]
  - Yes.

## Edge Case Coverage

- [x] CHK006 - Are too long melodies and unknown methods covered? [Gap]
  - Were missing; edge cases added.
- [x] CHK007 - Is it defined when nothing is written? [Coverage, Spec §FR-006]
  - Fewer than two families, also after refusals.

## Acceptance Criteria Quality

- [x] CHK008 - Can "unchanged melody" be measured? [Measurability, Spec §SC-002]
  - Start, length, pitch, loudness of every note.
