# Feature Specification: MG-3007 Originality screen: playable passages, detail beside the count, note source

**Feature Branch**: `feat/spec-ahead-10` (spec directory `3007-mg-3007-cap-provenance-audit-originality-screen-json-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3007: originality screen report: contributing events and margins playable (CX013-0260); unquantised events playable and hand-offs reconstructed (CX013-0263); passage, commonness and context shown beside the count (CX013-0296); the screen lists each reference compared and the note source of the delivered MIDI (CX016-0332); planted runs must be rejected."

## What is already on main

- Each compared reference is already listed in every report (`sources`, with label, provenance and identity; MG-669, tested by `cli.r6_studio_screen` and `core.r6_screen`). AC-4's first half is therefore met; this feature adds only the note source.
- Matched passages are already located (MG-1244 `passage`, MG-3806 combined-mode `spans` with tracks, ticks and bars), and commonness weighting exists when a background corpus is given (MG-1242 `weighted_overlap`).

What is missing: a person cannot listen to a matched passage, the count of shared patterns is not shown next to its passage,
commonness and musical context, and the bundle's screen does not say which notes it screened compared with the MIDI that
was delivered.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: How are clips and detail asked for? → A: `studio screen ... --clips DIR [--clip-margin BARS]` and `studio screen ... --detail`; the bundle export gains `--originality-screen-detail` (valid only with `--originality-screen`), which adds the detail and the note source to `originality_screen.json`; the bundle writes no clips.
- Q: What is "the count" a match shows? → A: The number of shared melodic patterns (n-grams) between the song line and the reference line, the numerator of the existing overlap share, so overlap = count / the reference line's patterns; for a combined-mode passage, also its equal notes.
- Q: Where does the section name come from? → A: The song's stored sections; the context names the section holding the passage's first note, or "no section" when the song has none, and the bar range from the passage.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Listen to each matched passage (Priority: P1)

The person screens a song in the combined mode and asks for clips. For every matched passage the screen writes two short
MIDI files, one from the song and one from the reference, holding every note that contributed to the passage plus a margin
before and after it, at the notes' own timing and loudness (not the grid the detector compares on). When the matched line
moves from one track to another inside the passage (a hand-off), each track's notes are kept on their own track, so the
clip plays as the song does.

**Why this priority**: AC-1 (CX013-0260) and AC-2 (CX013-0263).

**Independent Test**: a song whose melody copies a reference phrase, played half by a flute and half by a violin, gives one passage; its song clip holds both tracks, notes slightly off the grid keep their exact timing, and one bar of margin sits on each side.

**Acceptance Scenarios**:

1. **Given** a combined screen with clips requested, **Then** each passage entry names its two clip files and their sha256, and each clip holds exactly the contributing tracks' notes inside the passage plus the margin, at their stored timing, velocity and length.
2. **Given** a passage crossing two tracks, **Then** the clip has both tracks with their own notes and names.
3. **Given** a planted clip (a contributing note moved to the grid, a hand-off track dropped, the margin missing), **Then** the test rejects it.

---

### User Story 2 - See passage, commonness and context beside the count (Priority: P2)

With the detail request, each match line shows, next to its overlap, the count of shared patterns, the located passage,
the commonness (the weighted overlap with a background corpus, or a stated "no background corpus" note) and the context
of the passage in the song: the section name and bar range, and the bar range in the reference.

**Why this priority**: AC-3 (CX013-0296).

**Independent Test**: a match in the song's chorus at bars 17-20 shows its shared count, the passage, "chorus, bars 17-20" and, with a background corpus, its weighted overlap.

**Acceptance Scenarios**:

1. **Given** detail requested, **Then** every match carries shared count, passage, commonness and context; without a located passage the context says why.
2. **Given** a planted report whose count disagrees with the passage's notes or whose context names the wrong section, **Then** the test rejects it.

---

### User Story 3 - The note source of the delivered MIDI (Priority: P2)

When the bundle export runs the screen with the detail request, the report names the MIDI file it describes, its sha256,
the tracks screened and the tracks left out (for example muted tracks left out of the delivered MIDI), and it screens
exactly the notes of that delivered MIDI.

**Why this priority**: AC-4's remaining half (CX016-0332).

**Independent Test**: a bundle exported without muted tracks screens only the audible tracks, and its report names `full.mid`, its sha256 and the muted track as left out.

**Acceptance Scenarios**:

1. **Given** a bundle with detail, **Then** the note source names the delivered file, its sha256 equal to the written file, and screened and left-out tracks.
2. **Given** the studio screen of a project with detail, **Then** the note source names the project branch and revision screened.
3. **Given** no detail request, **Then** every report and file is byte-identical to today's.

### Edge Cases

- Clips requested outside the combined mode: the top-mode passage of each hit gives one clip pair from its own tracks; a match without a located passage has no clip and says why.
- More passages than the screen keeps (64): clips only for kept entries.
- A margin reaching before the song's start or after its end: cut at the edge, and the clip says how many margin bars it kept.
- A reference given only as lines without a whole song: the reference clip holds those lines' notes.
- Refusals: a margin outside 0..4 bars or a margin without the clips request is a usage error (exit 2); a clip file that already exists is refused without the overwrite option (exit 7) and nothing is written; the bundle detail option without the bundle screen option is a usage error (exit 2).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio screen command MUST offer an opt-in clips request (the bundle writes no clips) writing, for each kept passage, a song clip and a reference clip.
- **FR-002**: A clip MUST hold every note of every contributing track that overlaps the passage widened by the margin (1 bar each side by default), with stored onset, length, pitch and velocity, each track kept apart under its name.
- **FR-003**: Each passage entry MUST name its clip files, their sha256 and the margin kept.
- **FR-004**: The screen MUST offer an opt-in detail request adding to each match: shared count (the shared patterns behind its overlap share), passage, commonness (weighted overlap or "absent" with reason) and context (song section name and bars; reference bars).
- **FR-005**: With detail in the bundle export, the screen MUST read the delivered MIDI's notes and name the delivered file, its sha256 and the tracks screened and left out; with detail in the studio, it names the branch and revision.
- **FR-006**: Without the requests, reports, bundles and stored songs stay byte-identical; detector, threshold and outcome rules are unchanged; offline; no provider.

### Key Entities

- **Clip**: passage index, side (song or reference), file, sha256, tracks, margin bars kept.
- **Match detail**: shared count, passage, commonness, context.
- **Note source**: kind (bundle or project), file and sha256 or branch and revision, screened tracks, left-out tracks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the hand-off fixture the clips hold both tracks, exact off-grid timings and one bar of margin each side (backlog.mg_3007.ac01_clips_contributing_margins, backlog.mg_3007.ac02_unquantised_handoffs).
- **SC-002**: On the chorus fixture every match shows count, passage, commonness and "chorus, bars 17-20" (backlog.mg_3007.ac03_detail_beside_count).
- **SC-003**: A bundle without muted tracks reports the delivered file, its sha256 equal to the written file and the muted track left out (backlog.mg_3007.ac04_note_source).
- **SC-004**: Six planted faults (a note snapped to the grid, a hand-off track dropped, the margin missing, a wrong count, a wrong section, a wrong sha256) are each rejected (backlog.mg_3007.ac01_planted).

## Assumptions

- The four asks are read as stated; "playable" means a standard MIDI file the person can open; no audio is rendered.
- The margin of 1 bar is a default the person may change from 0 to 4 bars.
- No metric and no CHART input is involved; the screen's detection, threshold and outcome do not change.

## Notes

- **GUI split (studio window slot)**: play buttons for clips in the studio originality panel (`src/gui/originality_panel.*`) are a separate split.
