# Feature Specification: Cadential section endings, the export plan, the loss preview and the loss summary (MG-1530)

**Feature Branch**: `feat/w1-export-owner`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-1530 AC-1..AC-5 (source CAP-0175, actor musician, artifact exported MIDI or package). AC-1: with
boundary-aware melody mode on, every section's last melody note is a chord tone and longer than the section's median note;
the mode is saved with the song and re-realising gives the same hash. AC-2: the export dialog lets the person choose the
destination and shows the list of files it will write before anything is written. AC-3: before export the preview lists,
per track, the values that will be filled with defaults and the controllers that will be missing, in two separate lists.
AC-4: the export summary reports MIDI losses, MusicXML losses and key-name changes as three separate counts. AC-5: merged
into AC-1, no separate acceptance.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run).

- Q: How is the median length taken when a section has an even number of melody notes? → A: The mean of the two middle
  lengths after sorting; the ending note must be strictly longer than that value, measured on the section's final notes.
- Q: Which note is "last" when two melody notes start at the same latest tick? → A: The higher one; the other notes keep
  their pitch and length.
- Q: Which lead tracks does the mode change when a song has several? → A: Every lead track, each on its own notes.
- Q: Where does the studio show the three counts? → A: In the bundle export's status message, as "MIDI losses <a>,
  MusicXML losses <b>, key name changes <c>", beside the existing item count.
- Q: Does the guided export dialog's preview change what is written? → A: No; it is information only, shown under the file
  list and refreshed with it, and the written files keep their bytes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Melody phrases that end at the section boundary (Priority: P1)

A musician generates a song and wants each section's melody to sound finished at its last bar: the last melody note of a
section lands on a note of the chord under it and is held longer than the section's typical note. They switch on
boundary-aware melody mode (`midigenesis generate --boundary-melody`). The song remembers the mode, so generating it again
from its record gives the same song, byte for byte.

**Why this priority**: section endings that stop on a passing tone in the middle of a run are the most common "unfinished"
complaint about generated melodies; this is the musical part of the feature.

**Independent Test**: `backlog.cap_0175.ac01_boundary_aware_melody_endings` generates the same song with the mode off and
on, checks every section's last melody note in the mode-on song, checks that the mode-off song has at least one section
that does not meet the rule (so the mode really changes endings), and re-realises the mode-on song from its recorded
request and compares the MIDI hash.

**Acceptance Scenarios**:

1. **Given** a preset with a melody (lead) track and the mode on, **When** the song is generated, **Then** in every
   section with melody notes, the melody note that starts last is a tone of the chord sounding at its start, and, when the
   section has two or more melody notes, its length is greater than the median length of that section's melody notes.
2. **Given** the same request with the mode off, **When** the song is generated, **Then** it is byte-identical to a song
   generated before this feature, and at least one section of the test song does not meet the rule of scenario 1.
3. **Given** a mode-on song, **When** its compose request is written and read back and the song is generated again from
   it, **Then** the request still carries the mode, the song records the mode, and the canonical MIDI hash is identical.

---

### User Story 2 - See every file before the export writes anything (Priority: P1)

A musician opens the guided export, chooses the destination folder and name, and sees the list of every file the export
will write before anything is written. Pressing Export writes exactly the listed files.

**Why this priority**: the person decides where their music goes; nothing may appear on disk they were not shown.

**Independent Test**: `backlog.cap_0175.ac02_export_plan_before_write` plans an export into a chosen destination, checks
that planning created nothing on disk, runs the export with that plan and compares the written files with the plan.

**Acceptance Scenarios**:

1. **Given** a song and a destination folder that does not exist yet, **When** the export is planned, **Then** the plan
   lists the files under that destination and nothing is created on disk.
2. **Given** that plan, **When** the export runs, **Then** the written files are exactly the listed files, same names and
   count.

---

### User Story 3 - See what each track loses before exporting (Priority: P2)

Before exporting, the musician sees, for each track, two lists: the values the export will fill with defaults (things the
song does not state, which the file needs) and the controllers the export will not carry. They can fix the song first.

**Why this priority**: a person can only fix what they see; mixing "filled in" with "left out" hides which one needs
attention.

**Independent Test**: `backlog.cap_0175.ac03_track_loss_preview_two_lists` builds a planted song with a track that has no
name and velocities outside 1..127, a track with bank select, program change and ordinary controllers, and a muted
track with controllers, and checks both lists per track for the guided export's choices and for a bundle with a score.

**Acceptance Scenarios**:

1. **Given** a track with no name, **When** the preview is made, **Then** its defaults list names the track name that will
   be written and its missing-controllers list does not mention it.
2. **Given** a track with controller events, **When** the preview is made, **Then** its missing-controllers list names each
   controller left out with its event count and where it is left out: with "No program changes" the program changes and
   bank selects (CC 0, CC 32) of every MIDI file; with "Leave out muted tracks" every controller of a muted track; with a
   score (bundle export) every controller, from score.musicxml. Its defaults list does not mention controllers.
3. **Given** the guided export dialog, **When** it shows the plan, **Then** it also shows the preview as two labelled
   lists per track ("filled with defaults", "controllers missing").

---

### User Story 4 - One summary line with three counts (Priority: P2)

After a bundle export, the musician sees how many differences the MIDI files have, how many the MusicXML score has, and how
many key names were changed, as three separate numbers.

**Why this priority**: a single total hides whether the score or the MIDI lost something; a key name change is harmless
for playback but matters for notation.

**Independent Test**: `backlog.cap_0175.ac04_loss_summary_by_target` exports a planted song with a MIDI rewrite, score
losses and a key the MIDI key signature cannot name, and checks the three counts against the export report items.

**Acceptance Scenarios**:

1. **Given** an export report, **When** the summary is made, **Then** key_change items count as key-name changes, other
   items of MIDI files count as MIDI losses and other items of the score count as MusicXML losses, and the three counts add
   up to the number of report items.
2. **Given** `midigenesis export`, **When** it finishes, **Then** it prints one line
   `export_summary: midi_losses=<a> musicxml_losses=<b> key_name_changes=<c>`, and the studio's bundle export message
   names the same three counts.

### Edge Cases

- A section without melody notes is skipped (nothing to end). A section with one melody note only needs the chord-tone
  rule: one note is its own median, so "longer than the median" cannot apply.
- When the last melody note cannot be held past the median before the section ends, it is removed and the rule is applied
  to the note before it; removed notes are counted in the compose report.
- No chord sounding at the note's start: the latest chord that started before it is used; a song without chords uses the
  tonic triad of the song's key.
- A song without a lead track: the mode does nothing and the compose report says so.
- The preview of a song without tracks is empty; a track with nothing to report shows two empty lists ("none").
- An export report with no items gives three zero counts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Song generation MUST offer an opt-in boundary-aware melody mode (CLI `generate --boundary-melody`); off by
  default, and with it off generation is byte-identical to before.
- **FR-002**: With the mode on, for every section and every lead track, the lead note that starts last in the section
  MUST be a chord tone of the chord sounding at its start (moved to the nearest chord tone, the lower one on a tie) and,
  when the section has two or more lead notes, MUST be longer than the median length of the section's lead notes (the mean
  of the two middle lengths for an even count; ties for "last" go to the higher note; every lead track is treated; held to
  the section's end; if that is still not longer, the note is removed and the previous note is treated the same way).
- **FR-003**: The mode MUST be saved with the song (song metadata `melody_endings` = `boundary`) and in the recorded compose
  request (`boundaryMelody`, written only when on), and re-generating from the recorded request MUST give the same canonical
  MIDI hash (`midigenesis reproduce`).
- **FR-004**: The guided export MUST let the person choose the destination folder and name and MUST list every file it will
  write before writing anything; running it MUST write exactly the listed files (the existing MG-524 behaviour, now proven
  by the AC-2 test).
- **FR-005**: A Qt-free track loss preview MUST give, per track, two separate lists: values filled with defaults (an empty
  track name written as the role name; note velocities outside 1..127 written as 1 or 127, counted; pitch bend values
  outside -8192..8191 written at the nearest end, counted) and controllers missing (per controller: CC number, or program
  change, the event count and where it is left out), for the export's choices (program changes on or off, muted tracks
  kept or left out, score written or not).
- **FR-006**: The guided export dialog MUST show the preview as two separately labelled lists per track before export,
  in a list with the accessible name "Export loss preview", refreshed whenever the file list is.
- **FR-007**: A loss summary MUST count the export report's items in three separate counts (MIDI losses, MusicXML losses,
  key-name changes) whose sum is the item count.
- **FR-008**: `midigenesis export` MUST print the summary line and the studio's bundle export message MUST name the three
  counts; the bundle's files (export_report.json included) MUST keep their bytes.

### Key Entities

- **Boundary-aware melody mode**: an opt-in generation setting; stored in the compose request and the song metadata.
- **Track loss preview**: per track, `defaults` (what is filled in and with what) and `missingControllers` (controller
  number, event count, files that drop it).
- **Loss summary**: three counts over the export report items.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the AC-1 test song with the mode on, 100% of sections with melody meet the ending rule; with the mode off,
  at least one section does not; re-realising gives the identical MIDI hash.
- **SC-002**: Planning an export creates 0 files or folders; the written file list equals the planned list exactly.
- **SC-003**: For the planted song, each track's two lists hold exactly the planted defaults and controllers, with no item
  in the wrong list.
- **SC-004**: For the planted song, the three counts equal the planted MIDI, MusicXML and key-name differences and add up
  to the report's item count.
- **SC-005**: Existing bundles and songs generated without the mode keep their bytes (existing export and golden tests
  pass unchanged).

## Assumptions

- "Melody" means the lead tracks (role Lead), the tracks the MG-1543 theme and MG-1613 lyric steps also treat as melody.
- The mode runs after humanization and the lyric step and before channel assignment and the final-chorus lift (which
  moves notes and chords together, so chord tones stay chord tones).
- The guided export is the "export dialog" of AC-2 and AC-3; the bundle export (File > Export bundle, `midigenesis export`)
  is the "export summary" of AC-4, because only it writes both MIDI and MusicXML.
- The MIDI writers keep every controller event of a track they write; they leave out program changes and bank selects
  only with "No program changes", and a whole muted track only with "Leave out muted tracks". The score carries no
  controller events at all.
- Offline, deterministic, Qt-free core; no new dependency, download or provider call.
