# Feature Specification: MG-3000 The analysis shows accents per role, the local key and the metre map, each with its coverage

**Feature Branch**: `feat/spec-ahead-5`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3000 (capability evaluation-metrics, analysis screen), AC-1: "per-role accents, local key and metre map shown with coverage"; a planted run where that does not hold must be rejected (review ask CX012-0036).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How many bars does the song have, for every coverage share? → A: From bar 1 to the bar that holds the end of the last note or the end of the last section, whichever is later (a note ending exactly on a bar line does not open the next bar). A song with neither has 0 bars and every share is 0.
- Q: What is the median loudness of a track with an even number of notes? → A: The mean of the two middle values; a note is accented when its velocity is at least median + 10.
- Q: Is the report also given to the AI tools (MCP `evaluate.metrics`, the song tool)? → A: No, not in this feature: only `midigenesis analyze` gets it. The AI tools and the Quality panel are follow-ups (see Notes), so no tool schema changes here.
- Q: Does a role cover a bar when a note started earlier is still sounding in it? → A: No. A bar counts when the role starts at least one note in it; held notes are the playing report's business (MG-3056).
- Q: What if the song has sections that leave gaps or overlap? → A: Key stretches follow the sections with at least one bar, in their stored order; bars in no section are listed as one unknown stretch each run, with the reason "no section", so the key coverage counts only bars in a known stretch and overlapping bars are counted once.

## Background

The song analysis reports metric values, the melody source, the expression and the playing report, but three things a reader needs to judge a song are missing or hidden: which parts carry the accents, which key each part of the song is in (only one song key is shown), and where the metre changes. Each of these readings is also only partly backed by the notes: a part that plays in 4 of 32 bars, or a stretch whose key cannot be told, looks the same as a full reading. The ask is to show the three readings together with how much of the song each one covers.

This is a report beside the metrics, like the playing report of MG-3056. It is not a metric: no metric value, registry row or stored score changes, and nothing the CHART reads changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which roles carry the accents (Priority: P1)

A person analysing a song sees, for every role that plays, how many of its notes are accented, the share of its notes that are accented, and in how many of the song's bars the role plays at all (its coverage).

**Why this priority**: accents are the reading most often asked for and the one most easily misread when a role plays only briefly.

**Independent Test**: a planted song with a bass that accents every fourth note in all bars and a lead that plays only in the last quarter of the song.

**Acceptance Scenarios**:

1. **Given** a planted bass whose every fourth note is clearly louder than the others, **When** the song is analysed, **Then** the bass shows 25% accented notes and a coverage of every bar.
2. **Given** a lead that plays only in bars 25-32 of a 32-bar song, **When** the song is analysed, **Then** the lead shows a coverage of 8 of 32 bars (25%), not the whole song.
3. **Given** a part whose notes all have the same loudness, **When** the song is analysed, **Then** it shows no accented notes.

---

### User Story 2 - See the local key with its coverage (Priority: P1)

The person sees the key of each section (or of each 8-bar stretch when the song has no sections), read from the notes alone, and the share of the song's bars whose key could be told. A stretch whose key cannot be told is listed as unknown with its reason (no notes, or two keys fit equally).

**Why this priority**: one song key hides modulations; a stretch without a readable key must not be shown as if it had one.

**Independent Test**: a planted two-section song, the first in C major, the second in E major, and a planted song whose second half is silent.

**Acceptance Scenarios**:

1. **Given** a song whose first section is in C major and whose second is in E major, **When** it is analysed, **Then** two stretches are listed with C major and E major and the key coverage is 100%.
2. **Given** a 16-bar song with sections A (bars 1-8) and B (bars 9-16) whose bars 9-16 have no notes, **When** it is analysed, **Then** bars 9-16 are listed as unknown ("no notes") and the key coverage is 50%.

---

### User Story 3 - See the metre map (Priority: P2)

The person sees each metre run of the song: its metre, its first bar and its number of bars, and the share of the song's bars the map covers.

**Why this priority**: most songs have one metre; the map matters for the songs that change, and those are where readings go wrong.

**Independent Test**: a planted song in 4/4 for 8 bars and 3/4 for 4 bars.

**Acceptance Scenarios**:

1. **Given** a song in 4/4 for bars 1-8 and 3/4 for bars 9-12, **When** it is analysed, **Then** the map lists two runs, 4/4 from bar 1 for 8 bars and 3/4 from bar 9 for 4 bars, covering all 12 bars.
2. **Given** a song with no metre change, **When** it is analysed, **Then** the map lists one run over the whole song.

---

### Edge Cases

- A song with no notes: no roles, no key stretch when it has no sections, and each section listed as unknown ("no notes") when it has sections, the metre map still listed; no division by zero (coverage shares are 0, and the song length is 0 bars when there is no note and no section).
- Drums and percussion are listed with their accents (loudness accents are meaningful for them) but never read for the key.
- Several tracks with the same role are read together as that role; the report also names the tracks of each role.
- A metre change after the last note: the run is listed with 0 bars, and the song length counts up to the end of the last note or section, whichever is later (FR-010).
- A stored song or project made before this feature replays and analyses exactly as before, apart from the added report; the existing parts of the analysis output and every metric value are unchanged.
- `analyze --all` output stays byte for byte as it is (it is compared by other readers) and does not get the report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every role that has at least one note, the report MUST give the role's tracks, its note count, its accented-note count and share, and its coverage: the bars in which the role starts at least one note (a note held into a bar does not cover it), as a count and as a share of the song's bars.
- **FR-002**: A note MUST count as accented when its loudness (velocity) is at least 10 above the median loudness of its own track (the mean of the two middle values for an even count); a track whose notes all have the same loudness has no accented notes. The rule is stated in the report as a convention.
- **FR-003**: The report MUST list the local key of each section, or of each 8-bar stretch from the first bar when the song has no sections (the last stretch may be shorter), read from the notes that start in that stretch only, with drums and percussion left out. A stretch whose key cannot be told MUST be listed as unknown with the reason "no notes", "tied" (two keys fit equally) or "no clear key" (the notes fit no key better than the others); bars in no section are listed as unknown with the reason "no section", and bars where sections overlap are counted once.
- **FR-004**: The key coverage MUST be the share of the song's bars that lie in a stretch with a known key.
- **FR-005**: The report MUST list each metre run (numerator, denominator, first bar, bar count) and the metre coverage: the share of the song's bars the runs cover.
- **FR-006**: The report MUST appear in the song analysis (`midigenesis analyze`) as its own part, and MUST NOT appear in `analyze --all`.
- **FR-010**: The song length for every coverage share MUST be counted from bar 1 to the bar holding the later of the last note end and the last section end; with neither, it is 0 bars and every share is 0.
- **FR-007**: Existing metric values, the metric registry, stored scores and every existing part of the analysis output MUST stay as they are; stored songs and projects MUST load and replay unchanged.
- **FR-008**: A planted report that claims full coverage for a role, key or metre reading that the notes do not support, or that counts an equal-loudness part as accented, MUST be rejected by the feature's test.
- **FR-009**: The report MUST be computed offline from the song alone: no provider call, no network and no spend.

### Key Entities

- **Song context report**: the three readings below, each with its coverage.
- **Role accents**: role, tracks, notes, accented notes, accented share, bars covered, coverage share.
- **Key stretch**: first bar, bar count, key or unknown, reason when unknown.
- **Metre run**: numerator, denominator, first bar, bar count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each planted song of the user stories gives its known counts exactly and its shares within 0.001.
- **SC-002**: Each planted wrong report (a role coverage of 100% for a part that plays in a quarter of the bars, a key coverage of 100% with a silent half, a missing metre run, accents in an equal-loudness part) is rejected by the test: 4 of 4.
- **SC-003**: For every song of the existing analysis fixtures, every metric value and every existing part of the analysis output is unchanged, and `analyze --all` is byte-identical.

## Assumptions

- The accent rule (10 above the track's median) and the 8-bar stretch are conventions, not measured with listeners; no listening claim is made.
- The local key uses the existing notes-only key estimate of MG-2035 (the one used for section cadences), so its readings agree with that report.
- A song's metre map always starts at the first bar (the song format has a default 4/4 metre at bar 1); a separate "stated or default" flag does not exist for metre and is not added here.
- The studio's analysis screen (Quality panel) showing this report in words is a GUI part for the studio window slot and is proposed as a split (see Notes). This feature delivers the report and the command-line output.
- Dependencies: none open. The playing report of MG-3056 is the model for a report beside the metrics.

## Notes

- Proposed split: **MG-3000-gui** (studio window slot): the Quality panel shows the three readings and their coverage in words. Not planned here.
- Size: core report plus CLI output and one planted test, estimated at about 2-3 hours; no further split needed.
- No metric registry row and nothing the CHART reads: no research or owner ruling is needed.
