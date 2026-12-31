# Feature Specification: MG-3047 Recurrence report: exact recurrence and transformed recall labelled apart

**Feature Branch**: `feat/spec-ahead-10` (spec directory `3047-mg-3047-cap-provenance-audit-motif-recurrence-report-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3047: motif recurrence report: exact recurrence and transformed recall labelled apart (CX012-0079); planted run where it does not hold must be rejected."

## Reading of the ledger text (smallest testable reading)

The ledger names only "exact recurrence and transformed recall labelled apart". The reading used here: in the song's
recurrence report (`studio melody recurrence`, which lists every place a recorded theme, the hook or a repeated figure is
played), each place says whether it is an **exact recurrence** (the same pitches, the same rhythm, the same speed as the
reference place (the marked place for a marked hook, otherwise the earliest)) or a **transformed recall** (it comes back changed), and for a transformed recall it names each change.

## What is already on main

- The development report for one given motif (MG-680, test `core.r6_development_detector`) already names a type per
  place, with `exact` apart from the developed types. It is not changed.
- The recurrence report counts transposed, scale-moved and half- or double-speed statements as places, and shows a
  shift in semitones or "moved in scale", but it does not say whether a place is exact and does not name a speed
  change. A transposed recall and an exact repeat therefore look alike apart from one number.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: How does the person ask for the labels? → A: With the parameter `recall` set to true on `studio melody recurrence` (`--params {"recall": true}`); any other value type is refused as today's unknown or bad parameters are (`studio.usage.params`, exit 2).
- Q: Which place is the reference each label is compared with? → A: The one the report already measures shifts from: the marked place for a marked hook, otherwise the earliest place (for a theme, the hook and a figure alike). (Corrected at the plan step after reading the place finder: themes are compared with their first played place, not with the recorded notes.)

### Session 2026-12-23

- Q: Is the reference of the reading section and of the place label the first place? → A: No: it is the reference place (the marked place for a marked hook, otherwise the earliest), as the 2026-12-22 answer says; the reading section and Key Entities now say so (reader acac, 2026-12-23, requirements.md #6).

### Session 2026-12-31

Research's outside read of 2026-12-25 (group QUW); its sentences are taken over.

- Q: Which speeds can a place have against its reference place? → A: a quarter, half, the same, double and four times: the place
  finder accepts half to double speed against the recorded theme, so two places can be four times apart (FR-003).
- Q: Is a rest inside a return "timing shifted"? → A: yes, as is every other gap that differs from the scaled reference gap (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which returns are exact and which are changed (Priority: P1)

The person asks for the recurrence report with labels. Every place of every theme, of the hook and of every repeated
figure carries a label: exact recurrence or transformed recall. A transformed recall lists its changes: transposed (by
how many semitones), moved along the scale, quarter speed, half speed, double speed, four times speed, timing shifted (any gap that
differs from the scaled reference gap: a moved onset or an added rest) or durations changed. Each theme, the hook and each figure
also gives the two counts, exact and transformed.

**Why this priority**: the whole of AC-1 (CX012-0079).

**Independent Test**: a song whose theme is played as written in bar 1, unchanged in bar 9, a fifth higher in bar 17,
at half speed in bar 25, a fifth higher at double speed in bar 33, and as written with one onset 20 ticks late in bar 41
gives labels exact (reference), exact, transformed (transposed +7), transformed (half speed), transformed (transposed +7,
double speed), transformed (timing shifted), and counts exact 2, transformed 4.

**Acceptance Scenarios**:

1. **Given** the fixture song and labels requested, **When** the report is made, **Then** each place carries the label and the changes above, and the counts match.
2. **Given** a recall that is both transposed and at double speed, **When** the report is made with labels, **Then** both changes are listed.
3. **Given** a place that the report finds although an onset differs from the reference place's by some ticks, **When** the report is made with labels, **Then** it is a transformed recall with "timing shifted", never exact.
4. **Given** a planted report (an exact place labelled transformed, a transposed place labelled exact, a change missing, a wrong count), **When** the check reads it, **Then** the check rejects it.
5. **Given** any song, **When** the report is made without a label request, **Then** the report is byte-identical to today's.
6. **Given** a theme recorded in eighths, first played in quarters and later in sixteenths, **When** the report is made with labels,
   **Then** the later place has exactly one change, four times speed. **Given** the two places the other way round, **When** the report is
   made with labels, **Then** the one change is quarter speed (backlog.mg_3047.ac01_exact_and_transformed_apart).
7. **Given** a return with the notes, lengths and speed of the reference place and a rest of an eighth added inside, **When** the report is
   made with labels, **Then** its one change is timing shifted. **Given** rests that make every second gap twice as long, so that the same speed and half speed fit equally well,
   **When** the report is made with labels, **Then** the speed counts as the same and the one change is timing shifted
   (backlog.mg_3047.ac01_exact_and_transformed_apart).

### Edge Cases

- The reference place (the marked place, else the earliest) is labelled exact with "reference" noted.
- A theme that is not checkable has no places and no counts; its reason stays.
- A hook in the "not declared" or "not played" state has no places to label; the counts are 0 and 0.
- A place matched along the scale has no single semitone shift: "moved along the scale" is its change, without a number.
- A return with a rest after every note, so that every gap is twice as long: half speed fits it exactly, so it is half speed with changed
  durations, not timing shifted (FR-003).
- A reference gap or length that can't be halved or quartered in whole ticks (481 ticks at double speed: 240.5): both ticks beside the
  exact value count as equal to it (FR-003). The reason: half a tick can't be played, so with full equality no return of such a
  reference could ever be plain double speed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recurrence report MUST offer an opt-in label request (parameter `recall`).
- **FR-002**: With it, every place MUST carry `exact` or `transformed`; exact means equal pitches, equal onset gaps and equal durations to the reference place at the same speed.
- **FR-003**: A transformed place MUST list each change from: transposed (with semitones), moved along the scale,
  quarter speed, half speed, double speed, four times speed, timing shifted, durations changed. The speed is the one of quarter, half,
  same, double and four times whose scaled reference gaps are closest to the gaps of the place, that is, with the smallest sum of the
  absolute differences between them, gap by gap (a gap is the time from one note's start to the next one's). On equal sums the first of this order
  counts: same, half, double, quarter, four times. The scaled reference gap is the reference gap at that speed: twice as long at half speed,
  half as long at double speed, and so on. Timing shifted means that any gap differs from the scaled reference gap by a tick or more, for
  whatever reason: a shift or an added rest. Durations changed means that any note's length differs from the reference note's length, scaled
  in the same way, by a tick or more.
- **FR-004**: Each theme, the hook and each figure MUST carry the counts of exact and transformed places.
- **FR-005**: Without the request, the report, the place-finding rules and the metrics `longform.theme_recurrence`, `song.hook_recurrence` and `song.hook_distinctiveness` are unchanged; read-only, offline.

### Key Entities

- **Place label**: recall (exact or transformed), changes (list), reference (true for the reference place: the marked place for a marked hook, otherwise the earliest).
- **Recall counts**: exact, transformed, per theme, hook and figure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixture the six places get exactly the labels and changes of User Story 1, and counts exact 2 and transformed 4 (backlog.mg_3047.ac01_exact_and_transformed_apart). A theme recorded in
  eighths, first played in quarters and later in sixteenths, gives the later place exactly one change: four times speed; the other way
  round, quarter speed. Each return of scenario 7 has exactly one change, timing shifted.
- **SC-002**: Four planted faults are each rejected (backlog.mg_3047.ac01_planted).
- **SC-003**: The default report of the test's song (the MGL song that cli.studio_hook_recurrence writes) is byte for byte that of the
  build before this feature (c3c9a59fe9), apart from the envelope's content hash and revision, which are new in every run; the test holds
  its SHA-256. A later feature that changes this song's notes renews the stored value and says so.

## Assumptions

- The labels describe the notes; they are not a quality judgement and feed no score.
- No metric and no CHART input changes; no registry row is added.

## Notes

- **GUI split (studio window slot)**: an exact/transformed marker in the studio's recurrence view is a separate split.
- Labels are strict to the tick (a difference of one tick counts, less than one tick can't be played): in a humanised song nearly every return is a transformed recall with "timing shifted".
