# Feature Specification: MG-3004 Motif details: playable pairs, labelled relatives, a chosen start and flagged static figures

**Feature Branch**: `feat/spec-ahead-5`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3004 (capability evaluation-metrics, motif details), three review asks: AC-1 "paired bars playable; transposed and rhythm-changed pairs labelled" (CX012-0205); AC-2 "composer-selected start used; pickup handled" (CX012-0188); AC-3 "occurrences annotated; static pitches flagged" (CX013-0018). Each with a planted run that must be rejected.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the person give the chosen start? → A: With the existing `track` parameter plus `start` ("BAR:BEAT", bars and beats from 1, for example "1:4.5") and `start_notes` ("4" to "8"), all strings like the existing parameters; `start` without `track` is refused (studio.usage.params).
- Q: When exactly is a place a pickup? → A: When its first note does not start on a bar line and a later note of the same figure starts at or after the next bar line; the downbeat bar is the bar that begins at that bar line.
- Q: Is the number of relatives limited? → A: Yes: at most 64 per motif in order of start, with `relatives_truncated` true when more were found (lead ruling 2026-12-24, research R161: cap 64; this replaces the first default of 32).
- Q: Do ostinatos get relatives or a chosen-start reading? → A: No; ostinatos only get the static flag and bar ranges. Relatives are searched for motifs and the chosen motif.
- Q: Which notes of a part are compared? → A: The part's melody line as motif discovery reads it (the highest note at each start), so relatives and places speak about the same notes.

## Background

`studio melody motifs` lists the motifs found on the notes alone: a figure of 4 to 8 notes that returns literally (same pitches, onsets and durations) in two or more places, with ostinatos listed apart. Reviewers asked for more detail from it:

- the places are given in ticks and a bar:beat position, but not as a bar range a person can play;
- a figure that returns transposed, or with the same pitches in another rhythm, is not shown at all, because only literal returns count;
- the composer cannot say "the motif starts here", and a figure that starts with a pickup before the bar line is placed in the wrong bar;
- a "motif" made of one repeated pitch looks the same as a melodic one.

This feature adds these details to the motif report. It does not change which figures count as motifs or ostinatos, and no metric reads the report (the motif report feeds no catalogue metric and nothing the CHART reads).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Play a pair of places and see how they differ (Priority: P1)

A composer looking at a motif sees for every place the bars it spans in a form they can hand to the loop player, and sees the figure's transposed and rhythm-changed returns listed and labelled apart from its literal places.

**Why this priority**: the reviewers' first ask; without it a person cannot check a reported pair by ear.

**Independent Test**: a planted melody with a 5-note figure in bar 1, the same figure literally in bar 3, transposed up a fifth in bar 5, and with the same pitches in a dotted rhythm in bar 7.

**Acceptance Scenarios**:

1. **Given** the planted melody, **When** the motifs are listed, **Then** the motif has two places, in bars 1-1 and 3-3, each with a playable bar range ("1-1", "3-3").
2. **Given** the same melody, **When** the motifs are listed, **Then** the motif has one relative labelled transposed (+7 semitones) in bar 5 and one labelled rhythm-changed in bar 7, each with its bar range, and neither counts as a place.
3. **Given** a figure whose return is both transposed and in another rhythm, **When** the motifs are listed, **Then** that return is not listed (it is neither of the two kinds).

---

### User Story 2 - Choose where the motif starts, including a pickup (Priority: P2)

A composer names the note where their motif starts; the report searches that figure (from that note, of the given length) and lists its literal places and relatives as for a found motif. When the figure begins with a pickup before a bar line, its places are labelled as pickup figures and counted in the bar where their first note sounds, with the bar of the first downbeat shown too.

**Why this priority**: a composer's own reading of the motif matters more than the automatic one, but the automatic listing already works without it.

**Independent Test**: a planted 4/4 melody whose 5-note figure starts on the last eighth of bar 1 (a pickup) with its other four notes in bar 2, and returns the same way from the last eighth of bar 3.

**Acceptance Scenarios**:

1. **Given** the planted pickup melody and a chosen start at bar 1 beat 4.5 with 5 notes, **When** the motifs are listed, **Then** a chosen motif is reported with places starting in bar 1 and bar 3, each labelled pickup with its downbeat bar 2 and 4, and bar ranges "1-2" and "3-4".
2. **Given** a chosen start that falls on no note of the part, **When** the motifs are listed, **Then** the request is refused with a clear error naming the start, and nothing else is reported as if it were the chosen motif.
3. **Given** no chosen start, **When** the motifs are listed, **Then** the report is the automatic one, as before, with no chosen motif.

---

### User Story 3 - Read each occurrence and see static figures flagged (Priority: P2)

Every listed occurrence (place or relative) carries its bar, its bar:beat position, its section label when the song has sections, and, for a relative, what differs (the transposition in semitones, or which onsets and lengths changed). A figure all of whose notes have one pitch is flagged as static.

**Why this priority**: helps reading; the main lists already exist.

**Independent Test**: a planted melody with a repeated one-pitch rhythm figure and a melodic figure, in a song with sections.

**Acceptance Scenarios**:

1. **Given** a motif whose places lie in sections "verse" and "chorus", **When** the motifs are listed, **Then** each place names its bar, position and section.
2. **Given** a motif made of five notes on one pitch, **When** the motifs are listed, **Then** it is flagged static; a melodic motif is not.

---

### Edge Cases

- A relative that overlaps a literal place or another relative is not listed twice; literal places win over relatives, transposed over rhythm-changed.
- A transposition of 0 semitones with the same rhythm is a literal place, never a relative.
- A song without sections: occurrences carry no section label (the field says none).
- A chosen start on a drum or percussion part, or on a part that does not exist, is refused like a wrong track today.
- A chosen figure longer than the notes left in the part is refused with the number of notes available.
- A figure crossing a metre change: bar ranges use the song's own bars.
- Stored songs and projects read exactly as before; the existing fields of the report (motifs, places, ostinatos, shared, outcome) keep their values.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every place and relative MUST carry its first and last bar (1-based, the bars of its first note start and last note end; a note ending exactly on a bar line does not open the next bar) and a bar range in the form accepted by the loop player (`render --loop-bars A-B`).
- **FR-002**: For every motif the report MUST list relatives: other spans of the same part with the same number of notes that either (a) have the same rhythm (onset offsets and durations) and the same intervals but another first pitch, labelled `transposed` with the semitones, or (b) have the same pitches but another rhythm, labelled `rhythm_changed`. Relatives MUST NOT be counted as places and MUST NOT change which figures are motifs. No two occurrences share a note: literal places win over relatives, transposed over rhythm-changed, earlier over later. At most 64 relatives are listed per motif, in order of start, with a truncation flag; ostinatos get no relatives. All comparisons use the part's melody line as motif discovery reads it.
- **FR-003**: The person MAY name a start (the `track` parameter, `start` as "BAR:BEAT", beats counted in the metre's beat and given in halves and `start_notes` from 4 to 8, 4 when absent); the report MUST then add a chosen motif read from the first note that starts exactly at that point, with its literal places and its relatives as in FR-001 and FR-002, even when it returns only once or not at all.
- **FR-004**: A place whose first note does not start on a bar line, and one of whose later notes starts at or after the next bar line, MUST be labelled pickup with its downbeat bar (the bar that begins at that bar line); its bar range runs from the bar of its first note.
- **FR-005**: A chosen start that hits no note start, a figure length out of range or longer than the notes left, or a part that is not a pitched part MUST be refused with an error that names the cause; no partial result is given.
- **FR-006**: Every occurrence MUST carry its bar, its bar:beat position and the label of the section that holds its first note (none without sections); a relative MUST also say what differs (semitones, or the counts of changed onsets and changed lengths).
- **FR-007**: A motif, chosen motif or ostinato all of whose notes share one pitch MUST be flagged static.
- **FR-008**: The existing fields of the motif report and which figures count as motifs and ostinatos MUST stay as they are; stored songs and projects MUST read unchanged; no metric, registry row or stored score changes.
- **FR-009**: Planted wrong reports MUST be rejected by the feature's tests: a relative listed as a place; a transposed return labelled rhythm-changed; a pickup place counted in its downbeat bar only; a chosen start ignored (the automatic motif reported instead); a one-pitch motif not flagged static.
- **FR-010**: The report MUST be computed offline from the song alone: no provider call, no network, no spend.

### Key Entities

- **Occurrence**: a place or a relative: bars, bar range, position, section, pickup flag and downbeat bar, note ids.
- **Relative**: an occurrence with a kind (transposed with semitones, rhythm-changed with changed counts).
- **Chosen motif**: the figure read from the person's start, with its occurrences.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each planted melody of the user stories, the listed places, relatives, labels, bar ranges and flags match the expected ones exactly.
- **SC-002**: Each of the 5 planted wrong reports of FR-009 is rejected: 5 of 5.
- **SC-003**: For the existing motif test songs, every existing field of the report keeps its value: `backlog.cap_0234.ac01_untagged_motif_found_ostinato_not` and `cli.studio_melody_motifs_shared` pass without edits to their expectations.

## Assumptions

- "Paired bars playable" is read as: every occurrence gives a bar range the loop player accepts, so any two occurrences of a motif can be played; this feature does not start playback itself.
- The chosen start is given as part index, bar and beat (beats counted from 1, halves allowed) because that is how the report shows positions.
- Relatives are searched only within the motif's own part; cross-part sharing stays with the shared-motif list (MG-2045).
- Dependencies: the motif discovery of MG-1648 and the shared motifs of MG-2045, both on main.

## Notes

- Size: about 4-5 hours for all three asks. Proposed split: **MG-3004a** = AC-1 and AC-3 (bar ranges, relatives, annotations, static flag); **MG-3004b** = AC-2 (chosen start and pickup), which builds on MG-3004a's occurrence fields. The plan and tasks are written so the two halves can be built one after the other.
- No metric registry row and nothing the CHART reads: no ruling is needed.
- A GUI view of the details belongs to the studio window slot (not planned here).
