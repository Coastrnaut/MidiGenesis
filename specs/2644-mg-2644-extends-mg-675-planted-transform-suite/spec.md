# Feature Specification: Error rates of the motif detectors on planted songs

**Feature Branch**: `feat/g-build-prov` (spec folder `specs/2644-mg-2644-extends-mg-675-planted-transform-suite`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2644 (extends MG-675, planted-transform suite). What is still missing after MG-675: (1) recall and
false-positive rate with intervals per transform, because the fixture generator alone does not show how well a detector
works; (2) proof that every label names exactly the events that were changed, for the seeded faults as well as for the
transforms; (3) a check of the detectors over all voices, and a calibration report made independently of the detectors;
(4) the "section reorder" transform moves key and tempo changes with their sections.

**Background**: MG-675 plants one changed copy of a passage into each of 24 test songs, with a label of what was planted
where (seven transforms, four sizes). MG-681 plants one musical fault per class with a label. Two detectors look for a
passage: one in the top voice (MG-680) and one in all voices (MG-687). Their tests only say that planted copies are found;
nobody states how often a detector is wrong. Section reorder (MG-707) puts the sections of a song plan in another order.
Tempo and metre changes are written at bar numbers of the whole song, so today they stay at the old bar while the section
that had them moves away.

**Words used here**: *recall* is the share of planted copies that a detector finds. A copy is *found* when the detector
reports, in the planted part, a finding that starts inside the labelled place and is of the kind that belongs to the
transform (as its first or as a second reading). A *false positive* is such a finding where nothing was planted. A finding
*holds* when the notes at its place, read without the detector, really stand in the reported relation to the passage.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default (owner rule 2026-12-04).

- Q: Do cases count as found when the reharmonised or shortened copy happens to equal the passage and is reported as an exact copy? → A: No, only the kind of the transform counts; such cases are listed separately as "coincident", so the recall is not flattered.
- Q: Does a finding of another kind in the untouched place count as a false positive? → A: No, only the kind being tested; the findings of every kind are judged in the third story.
- Q: What does the wrong passage for the second false-positive rate look like? → A: The passage planted for the same transform in the next song (the last song uses the first), so it is real music and the choice is fixed.
- Q: Does a tempo change move when the section that has it does not move? → A: Every change goes with the section whose bars contain it; a tempo that merely continues into the next section is written again there when the new neighbour has another tempo.
- Q: Where does the report live? → A: In the repository beside the labels, made by the test program that checks it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - How often is a detector right and wrong (Priority: P1)

A researcher wants to use a motif detector in a study and needs its recall and its false-positive rate for each kind of
change, with an interval that tells how sure these numbers are.

**Why this priority**: without these rates a detector's finding cannot be read.

**Independent Test**: run the report on the 24 songs and compare its counts with a count made by hand for a small set of
planted cases.

**Acceptance Scenarios**:

1. **Given** the 24 songs with all planted copies, **When** the report is made, **Then** it lists for each detector and
   each transform the found and planted cases, the recall, and a 95% interval.
2. **Given** the same songs without the planted copy, **When** the detector looks for the same passage in the same place,
   **Then** each finding of the planted kind there counts as a false positive, with a rate and a 95% interval.
3. **Given** a passage taken from another song, **When** the detector looks for it in the place of the planting, **Then**
   findings there are counted as false positives in a second, separate rate.
4. **Given** a detector that always answers "found" (planted fault), **When** the report is made, **Then** its
   false-positive rate is 1, and a detector that never finds anything has recall 0.
5. **Given** a transform that was refused for a song, **When** the report is made, **Then** that case is listed as refused
   and is not counted in any rate.
6. **Given** the report kept in the repository, **When** it is made again without a network, **Then** it is the same text,
   and it lists what it does not show.

### User Story 2 - The label names exactly the changed events (Priority: P1)

A researcher relies on the labels as the truth. Each label must name every changed event once and no other event.

**Why this priority**: the rates of the first story are only as good as the labels.

**Independent Test**: compare the notes, chords and tempos of the song before and after with the label, without the
suite's own check.

**Acceptance Scenarios**:

1. **Given** any planted copy, **When** the song before and after are compared event by event, **Then** the removed, added
   and changed events are exactly the ones the label names, each once.
2. **Given** any seeded fault of the five classes, **When** the same comparison is made, **Then** the same holds.
3. **Given** a label in which one event has another start, pitch or part, or is named twice or left out, **When** it is
   checked, **Then** the check names that event.

### User Story 3 - All voices, and a calibration that does not trust the detector (Priority: P2)

A researcher wants to know in which voices a passage can be found, and what a finding is worth.

**Why this priority**: a detector that is only right in the top voice must say so.

**Independent Test**: plant the same passage in the top, middle and lowest voice and read the coverage table.

**Acceptance Scenarios**:

1. **Given** the same passage planted in the top, a middle and the lowest voice of a part, **When** both detectors run,
   **Then** the table shows which detector finds it in which voice; the detector for the top voice finds it only there.
2. **Given** all findings on the 24 songs, **When** each is checked against the notes by a rule that does not use the
   detector, **Then** the report lists per kind of finding how many hold, with a rate and a 95% interval, separately for
   the songs with odd and with even numbers.
3. **Given** a finding with a wrong transposition (planted fault), **When** it is checked, **Then** it does not hold.

### User Story 4 - Key and tempo changes move with their section (Priority: P1)

A researcher reorders the sections of a plan. Each section must keep the tempo, metre and key it had.

**Why this priority**: today a reordered song has its tempo change in the wrong section.

**Independent Test**: reorder a plan with a tempo change, a metre change and a key change in the second section and
compile it.

**Acceptance Scenarios**:

1. **Given** a plan whose second section is faster, in another metre and changes key, **When** the second and third
   sections change places, **Then** in the compiled song that section has its tempo, metre and key at its new place, and
   every other section has the tempo, metre and key it had before.
2. **Given** the same plan, **When** the reordering is undone, **Then** the original plan comes back.
3. **Given** a plan without tempo or metre changes after its start, **When** it is reordered, **Then** the result is the
   same as before this feature.
4. **Given** a reordered plan whose tempo change stayed at the old bar (planted fault: the MG-707 behaviour), **When** the
   declared change is checked, **Then** the check reports it.

### Edge Cases

- A tempo change inside a section, not at its first bar, keeps its distance from the start of the section.
- Two sections with the same tempo next to each other after the reordering need no tempo statement between them.
- A plan with a pickup before bar 1, or with a tempo change after the last section, is reordered; the change after the
  last section stays with the end of the song.
- A tempo or metre statement that repeats the value already in force is kept only while it changes something, so undoing a
  reordering gives back the same music, but not necessarily such a needless statement.
- Zero cases for a rate: the rate and interval are empty, not 0.
- A planted copy that equals the passage by chance (the same chord, or notes around it that complete it) and is reported as an
  exact copy is listed as coincident; it is not counted as found.
- The untouched song may really contain the passage at the place of the planting. It still counts as a false positive for
  that transform; the report says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST give for each detector and transform the planted, found, coincident and refused cases, the recall, and a
  95% score interval.
- **FR-002**: The report MUST give two false-positive rates with 95% score intervals for each detector and transform: in
  the untouched song at the place of the planting, and for a passage of another song at that place.
- **FR-003**: Because the four sizes in one song are not independent, the report MUST also give each rate per song (songs
  in which every planted case was found; songs with at least one false positive), with its own interval.
- **FR-004**: A check that does not use the suite's own checks MUST compare each label with the events (notes, chords, tempos and
  section lengths) before and after, for
  all seven transforms and all five fault classes, and name each event that is missing, extra, wrong or named twice.
- **FR-005**: The report MUST list for each detector the found and planted cases by voice: top, middle or lowest among the
  notes that sound in the same part at the same moments, or "only" when the planted copy is alone in its part.
- **FR-006**: The report MUST list for each kind of finding how many hold under a rule that reads only notes and chords,
  with a rate and a 95% interval, separately for two halves of the songs.
- **FR-007**: The report MUST say what it does not show: other songs, other passages, music by people, and the musical
  value of a finding.
- **FR-008**: Section reorder MUST give every section the tempo, metre and key it had before, in the compiled song.
- **FR-009**: Undoing a section reorder MUST give back the original plan when no tempo or metre statement repeats the value
  in force; otherwise a plan that compiles to the same song.
- **FR-010**: The declared-change check MUST report a tempo or metre change that did not move with its section.
- **FR-011**: A section reorder of a plan without later tempo or metre changes, every stored label and every planted song
  MUST stay as they are.
- **FR-012**: The report MUST be the same on each run, need no network, and be kept in the repository, where a test
  compares it with a fresh one.

### Key Entities

- **Case**: one song, transform and size, planted or refused.
- **Rate**: hits, cases, value, and the interval's two ends; empty when there are no cases.
- **Finding**: a place, a kind of change and its size, reported by a detector.
- **Section state**: the tempo and metre in force at the first bar of a section and the changes inside it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The report covers 2 detectors x 7 transforms on 24 songs, and planted + refused cases add up to 672 per
  detector.
- **SC-002**: The planted "always" and "never" detectors get false-positive rate 1 and recall 0.
- **SC-003**: All labels of the planted copies and of the seeded faults agree with the independent comparison, and every
  planted label error is named.
- **SC-004**: In 100% of the reordered plans of the test every section keeps its tempo, metre and key; the plan reordered
  the old way is reported.
- **SC-005**: No stored label file, fault file or existing test result changes.

## Assumptions

- "Interval" is the Wilson score interval at 95%, already used in this product.
- "Per transform" pools the four sizes; the per-song rate shows what this pooling hides.
- Keys written inside a section's own harmony already move with the section, because that harmony starts again with each
  section; the test proves it.
- The report is made by a test program for researchers; no new command or window is needed.

## Dependencies

- MG-675 (suite), MG-680 and MG-687 (detectors), MG-681 (faults), MG-707 (section reorder), all merged.
