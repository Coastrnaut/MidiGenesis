# Feature Specification: Audition a finding before and after its repair (MG-3779)

**Feature Branch**: `feat/g-critique-2`

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-3779 (split from MG-1459 AC-1 by the lead on 2026-12-20): "Studio: a located critique finding can be auditioned before and after its repair at its location (uses the existing A/B audition). AC-1: A located finding can be auditioned before and after its repair at its location. Test gui.critique.finding_audition_before_after [fail: The finding cannot be auditioned at its location.]"

## Clarifications

### Session 2026-12-20

- Q: Where does the panel get its findings from? → A: The host gives the panel the song and its findings (the inspector findings of the published song, with the import report when the song came from a MIDI file); the panel never re-reads files.
- Q: Which bar is "the finding's last bar" when its tick span ends exactly on a bar line? → A: The bar holding the last tick inside the span (end tick minus one), so a span ending on a bar line does not add the next bar; a span with no ticks (song-wide) is refused before any loading.
- Q: Which sides does the audition start on? → A: Side A ("before repair"), paused at the start bar, as the existing A/B load does.

### Session 2026-12-21

- Q: Where does a musician find the panel? → A: In the studio window's Roles dock (page Review > AI findings) as its own tab "Finding audition", and by the menu View > Roles > Finding audition. It is not placed inside the agent findings tab, because that tab exists only with an agent session on a song workspace, while the repairs that can be auditioned come from an imported MIDI file, which needs neither (FR-009).
- Q: Which findings does the studio list for a song that was not imported in this session? → A: The located findings that need no import report. The report is kept only while the song is open, so a reopened project has no hanging-note finding and the list says so (Edge Cases).
- Q: Can the pair be accepted from this panel? → A: No. The panel only plays; the repair itself is asked for where findings are repaired today (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear a finding before and after its repair (Priority: P1)

A musician looks at the located findings of the song (for example a hanging note found in an imported MIDI file, with its
repair preview "end the note at the next onset"). They choose the finding and ask to audition it. The studio prepares the
repair on a copy, loads the song before the repair as side A and the repaired copy as side B of the existing A/B audition,
puts both at the finding's bar and loops the finding's bars, so the musician hears exactly that place before and after
the repair and can switch between the two. The song itself is not changed.

**Why this priority**: It is the whole acceptance.

**Independent Test**: With a song that has one hanging note in bar 3, choose its finding and audition: side A is the
song, side B differs only in that note's end, both start at bar 3, the loop covers the finding's bars, the sides are
labelled "before repair" and "after repair", a switch keeps the position, and the song is unchanged.

**Acceptance Scenarios**:

1. **Given** a song with a located finding that has a repair preview, **When** the musician chooses it and presses "Audition before and after repair", **Then** the A/B audition holds the song as A ("before repair") and the repaired copy as B ("after repair"), both start at the first beat of the finding's bar, the loop covers the finding's bars with one bar before and after, and the panel names the finding's location.
2. **Given** that audition, **When** the musician switches to B and back, **Then** the position stays at the finding's place and only the repaired notes differ between the sides.
3. **Given** a finding whose repair is refused (no repair preview, a locked note, outside the finding's scope, no change), **When** the musician asks to audition it, **Then** the refusal is stated in words with its reason, nothing is loaded and the previous audition (if any) is kept.

4. **Given** the studio window with an imported MIDI file that has a hanging note, **When** the musician opens View > Roles > Finding audition with the keyboard, chooses the finding and presses the audition button, **Then** the panel shows the current song's findings and the pair is loaded at the finding's bar, without any other step.
5. **Given** the panel is open, **When** the song changes or another song is opened, **Then** the list shows the findings of the song that is now open.

### Edge Cases

- A song-wide finding (no notes, no ticks): no repair, so the audition is refused with the repair's reason (repair.no_target or repair.unavailable).
- A finding whose location starts in the last bar: the loop's lead-out is clipped to the song's end by the existing loop rule; the start bar is the finding's bar.
- The song changes after the audition was loaded: the existing A/B rule marks the pair stale and refuses play until it is loaded again.
- A project that was saved and opened again: its import report is gone, so its hanging notes are not listed; the other located findings are.
- No findings: the list is empty and the audition button is disabled, with a sentence saying there is nothing to audition.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer a finding audition panel listing the song's located findings (inspector findings, MG-1055), each with its code, location text and message.
- **FR-002**: For the chosen finding, "Audition before and after repair" MUST build the repaired copy with the existing repair rule (lock and scope checked, MG-1057) and never change the song.
- **FR-003**: On a repaired copy, the panel MUST load the existing A/B audition with side A = the song and side B = the repaired copy, labelled "before repair" and "after repair".
- **FR-004**: The audition MUST start both sides at the first beat of the bar holding the finding's start tick and loop the bars from that bar to the bar holding the finding's last tick (end tick minus one), with one bar of lead-in and one of lead-out.
- **FR-005**: The panel MUST state in words what is loaded: the finding's code and location, the bars looped and what the repair changed.
- **FR-006**: A refused repair MUST be stated in words with its code and reason; nothing is loaded and an earlier audition stays as it was.
- **FR-007**: Nothing is committed to the song and nothing is sent anywhere.
- **FR-008**: Every control is a labelled button or list with a keyboard mnemonic; the sides are named in text, never by colour alone.

- **FR-009**: The panel MUST be reachable in the studio window by menu and keyboard (View > Roles > Finding audition) and as a tab of the Roles dock, also without a song workspace and without an agent session. The studio gives it the open song and its findings, and renews them when the song changes.
- **FR-010**: The panel's play, switch and stop keys MUST work only while the panel has the focus, so that they do not collide with those of the compare panel.

### Key Entities

- **Located finding**: one finding with code, severity, track, position (bar.beat.tick), tick span, note ids and an optional repair preview.
- **Finding audition**: the pair (song, repaired copy), the start bar, the loop bars and the sentence describing them.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-005**: In `gui.critique.finding_audition_in_the_studio` the panel is reached in the real studio window by its menu action, lists the finding of an imported file and loads the pair at its bar.
- **SC-001**: In `gui.critique.finding_audition_before_after`, choosing a finding with a repair preview and auditioning it loads both sides and puts the play position at the finding's bar in 1 action.
- **SC-002**: The two sides differ only in the notes the finding names (0 other differences).
- **SC-003**: A refused repair loads nothing (the audition state is unchanged) in 100% of refusal cases tested.
- **SC-004**: The song's content is byte-identical before and after an audition.

## Assumptions

- The findings with a repair preview today are MG-1055 hanging notes (note.hanging, set_end); other finding codes are listed but refused with repair.unavailable until they gain a repair.
- The panel uses the existing A/B audition controller and panel. The compare panel of its own (MG-500) keeps its place; this panel has its own audition, so that auditioning a finding never replaces a comparison the musician has loaded.
- No listening claim is made: the tests check positions, loaded material and switches, not sound quality.
