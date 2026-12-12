# Feature Specification: Bar-copy and looping findings for leads

**Feature Branch**: `feat/b1000-metrics-2` (group MG-1253, MG-1264, MG-1270, MG-1233, MG-1234)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1264 (backlog group PG-40, source key R-IDEA-43202; nearest MG-082 and MG-671). Scope: analyze/critique on
a lead reports bar-copy share, longest exact repeat in bars and max consecutive bar copies, with a looping finding.
AC-1: an 8-bar lead where every bar copies the previous reports bar-copy share 7/8 and a looping finding [pass: planted
lead / fail: interval repeat only]. AC-2: a through-composed lead reports no looping finding [pass: planted lead / fail:
finding on any repeat].

## Clarifications

### Session 2026-12-12

The run is autonomous: each question was answered with the recommended, reversible default.

- Q: Where is the report shown, in the analysis or in the critic's output? → A: In `studio analyze --all --json`; the
  critic's records are compared byte for byte and stay unchanged.
- Q: From how many copies on is a lead called looping? → A: Three consecutive copies, so a bar heard four times in a row.
  Three times in a row is common phrase repetition.
- Q: Is a two-bar loop a looping finding? → A: No, not in this feature; it is visible in the longest exact repeat.
- Q: Do small differences of loudness break a copy? → A: No, loudness is ignored; start, duration and pitch decide.

## User Scenarios & Testing *(mandatory)*

The user is a person or agent who analyses a song and wants to know whether the lead melody is stuck on one bar.

### User Story 1 - Be told that a lead loops (Priority: P1)

A lead that plays the same bar again and again is the plainest sign of a melody that goes nowhere. The analysis says how
much of the lead is copied and names the bars where it is stuck.

**Why this priority**: it is the feature (AC-1). The existing repeat measure counts repeated interval figures, not bars.

**Independent Test**: analyse an 8-bar song whose lead repeats bar 1 eight times.

**Acceptance Scenarios**:

1. **Given** an 8-bar lead whose bars are all the same, **When** the song is analysed, **Then** the lead's bar-copy share
   is 7/8, its longest exact repeat is 4 bars, its maximum of consecutive bar copies is 7, and one `melody.looping`
   finding names the track and bars 1 to 8 (AC-1 pass).
2. **Given** a lead that repeats one interval figure at a new pitch in every bar, **When** it is analysed, **Then** the
   bar-copy share is 0 and there is no finding (AC-1 planted failure: counting interval figures would report a loop).

---

### User Story 2 - Not be warned about ordinary repetition (Priority: P1)

**Why this priority**: AC-2. Songs repeat on purpose; a warning on any repeat would be noise.

**Independent Test**: analyse a through-composed lead, and one whose 4-bar phrase comes back.

**Acceptance Scenarios**:

1. **Given** a lead whose bars all differ, **When** it is analysed, **Then** the bar-copy share is 0, the longest exact
   repeat is 0 bars and there is no finding (AC-2 pass).
2. **Given** a lead of form phrase, phrase (4 bars each, all bars inside a phrase different), **When** it is analysed,
   **Then** the longest exact repeat is 4 bars and there is no finding (AC-2 planted failure).
3. **Given** a lead that plays a bar three times in a row (two copies), **When** it is analysed, **Then** there is no
   finding; with a fourth time (three copies) there is one.

### Edge Cases

- Silent bars are neither copies nor counted: the share is over bars in which a lead note starts, and a silent bar ends a
  run of copies.
- A bar's content is where its notes start in the bar, how long they last and their pitches. Loudness is ignored. Bars of
  different length (meter change) are never copies.
- A song with several Lead tracks gets one entry per track. A song without a Lead track is measured on the whole-song
  melody line the melody metrics already use, and the entry says so. A song without any melody line gets an empty list
  and a stated reason, not a zero.
- A loop of two or more different bars (bar pattern 1 2 1 2) is not a run of bar copies. It shows in the longest exact
  repeat and gives no finding. This limit is stated in the report's note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio analyze --all --json` MUST report, for every lead, `bars` (bars in which a lead note starts),
  `bar_copies`, `bar_copy_share`, `longest_exact_repeat_bars` and `max_consecutive_bar_copies`, in a block
  `lead_repetition` with schema `mg.lead_repetition/1`. The block MUST state that a loop of two or more different bars
  gives no finding.
- **FR-002**: A lead MUST be every track with the Lead role that holds a note of positive duration and is not a
  percussion track; when there is none, the shared whole-song melody line, with `source` saying which tracks formed it.
- **FR-003**: A bar copy MUST be a bar with content that has the same length and content as the bar directly before it.
  `bar_copy_share` = bar copies / bars with content.
- **FR-004**: `longest_exact_repeat_bars` MUST be the largest number of bars L such that L consecutive bars come back,
  the same bar by bar, at a later place that does not overlap them. The first and last bar of the block must have
  content; silent bars may lie inside it. It is 0 when nothing comes back. The search covers the first 4096
  bars, so a very long file cannot stall the analysis; the other numbers cover the whole song.
- **FR-005**: `max_consecutive_bar_copies` MUST be the length of the longest unbroken run of bar copies.
- **FR-006**: An advisory finding `melody.looping` MUST be given for a lead exactly when
  `max_consecutive_bar_copies` is at least 3 (one bar heard four times in a row). It MUST use the existing finding
  record, name the track, span the whole longest run including the bar that is copied (the first such run on a tie),
  list its notes, and make no quality claim.
- **FR-007**: Without any melody line the block MUST hold an empty list and a `reason`.
- **FR-008**: The numbers MUST stay a report: no registered metric, composite score, gate or campaign guard changes, and
  `analyze` without `--all` prints what it printed before.
- **FR-009**: The measurement MUST be read-only, deterministic, offline and Qt-free.

### Key Entities

- **Lead repetition entry**: one lead with its source and the five numbers.
- **Looping finding**: an advisory finding located at the longest run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted looping lead gives 7/8, 4, 7 and exactly one finding on bars 1 to 8.
- **SC-002**: The transposed-figure, through-composed, two-phrase and two-copies leads give no finding.
- **SC-003**: Analysing the same song twice gives the same report byte for byte.

## Assumptions

- The report is added to `analyze`; the critic's report and its stored records are unchanged (the scope names analyze
  or critique, and the critic's output is compared byte for byte by existing records).
- The threshold of three copies is a documented convention, not a calibrated bound.
- `--all` is the right place because the default output of `analyze` is fixed by earlier contracts.
