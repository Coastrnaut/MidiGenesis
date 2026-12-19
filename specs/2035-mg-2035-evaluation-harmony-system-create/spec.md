# Feature Specification: Local-key cadences, three-voice counterpoint review and distinct voicing modes (MG-2035)

**Feature Branch**: `feat/g018-evaluation`
**Created**: 2026-12-19
**Status**: Draft
**Input**: Ledger MG-2035 (evaluation: harmony, system: create; source CAP-0453). AC-1 local key cadence check, AC-2 counterpoint review of three-voice tracks, AC-3 every voicing mode changes notes.

## Clarifications

### Session 2026-12-19

- Q: How are notes given to the upper, middle and lower voices when fewer than three start together? → A: Notes that start together keep their pitch order (higher note to the higher voice); among the voices free at that moment the system picks the assignment with the smallest total leap from each voice's last pitch (a voice with no note yet costs nothing); ties go to the outer voices first (one note: upper, then lower, then middle; two notes: upper and lower, then upper and middle, then middle and lower). After the split the three voices are named upper, middle and lower by mean pitch.
- Q: Where does the local-key cadence reading appear? → A: As a library reading beside the MG-1985 one, with the same row and JSON shape (schema name unchanged, key source `local_estimate` added as a value); no CLI, MCP or report output changes in this feature.
- Q: How long are the windows for a song without sections? → A: 8 bars, from bar 0, the last window shorter when the song length is not a multiple of 8.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cadence in a passage in another key is found (Priority: P1)

A song in C major has a section that moves to G major and closes there with D7 to G. The section cadence report reads every section in the one key of the whole song, so the D7-G close is read as II7-V in C and the G cadence is missed. The person asking for a local reading gets each section read in the key its own notes give, and the G cadence is reported as a perfect or imperfect authentic cadence in G.

**Why this priority**: it is the first acceptance item and the most visible wrong answer: a real cadence missed.

**Independent Test**: `backlog.cap_0453.ac01_apply_local_key_cadence_check` builds the C song with a G section and checks the local reading.

**Acceptance Scenarios**:

1. **Given** a song declared in C major whose second section is in G major and ends D7 then G with G on top, **When** the local-key cadence reading runs, **Then** that section is read in G major with key source `local_estimate` and its subtype is `PAC`.
2. **Given** the same song, **When** the existing section cadence reading (MG-1985) runs, **Then** its result is unchanged (the section is still read in the declared C major), so the existing report does not move.
3. **Given** a section whose own notes give no single key (tied or undefined estimate), **When** the local reading runs, **Then** that section falls back to the key the MG-1985 reading uses, with that reading's key source.
4. **Given** a song with no sections, **When** the local reading runs, **Then** it reads consecutive 8-bar windows (the last one shorter) labelled `window 1`, `window 2`, and so on.

---

### User Story 2 - Three-voice tracks are reviewed voice by voice (Priority: P2)

The counterpoint review splits a track into two voices only when it never sounds more than two notes at once; a track with three simultaneous notes gets only a texture note and its inner voice is never checked, so parallel fifths between the middle and lower voices go unreported.

**Why this priority**: three-voice writing (pads, chorales, string parts) is common and is checked today only on its outer lines at best.

**Independent Test**: `backlog.cap_0453.ac02_extend_counterpoint_review_three_voi` reviews a planted three-voice track.

**Acceptance Scenarios**:

1. **Given** a track that sounds at most three notes at once with parallel fifths only between its middle and lower voices, **When** the counterpoint review runs, **Then** a parallel-fifths finding is reported for that track naming the middle and lower voices.
2. **Given** the same track with the fifths only between the upper and lower voices, **When** the review runs, **Then** the finding names the upper and lower voices.
3. **Given** a track that sounds four or more notes at once, **When** the review runs, **Then** it keeps the existing texture finding and does not review voice pairs.
4. **Given** a two-voice track, **When** the review runs, **Then** the result is the same as before this feature.

---

### User Story 3 - Every voicing mode changes the notes (Priority: P3)

The five voicing modes (close, open, drop2, drop3, spread) should each give a different sound. On a three-note chord, drop3 today moves the same voice as drop2, so a plan that picks DROP3 for triads gets exactly the drop2 notes.

**Why this priority**: a no-effect setting misleads the person; it is a narrow fix in two places.

**Independent Test**: `backlog.cap_0453.ac03_realize_chord_voicing_mode_note` realises a triad in all five modes in both places chords are voiced.

**Acceptance Scenarios**:

1. **Given** a C major triad, **When** it is voiced in close, open, drop2, drop3 and spread, **Then** the five note sets are pairwise different, both in the MGL compiler's voicing step and in the harmony chord realisation.
2. **Given** a triad voiced drop3, **When** the notes are read, **Then** the second and third voices from the top are each an octave lower than in close position (drop 2 and 3).
3. **Given** a chord of four or more voices, **When** it is voiced drop3, **Then** the notes are the same as before this feature.
4. **Given** an MGL plan with VOICING DROP3 on triads, **When** it is compiled, **Then** no warning says the mode had no effect.

### Edge Cases

- Local key: a section whose estimate ties between keys, or has no pitched notes, uses the fallback key; a declared key change inside the song wins over the local estimate for the sections it covers (a declared change is a stated fact, the estimate a guess).
- Local key: windows on a song without sections start at bar 0 and never overlap.
- Counterpoint: notes that start together keep their pitch order across the voices; when a note starts while all three voices still sound (a fourth simultaneous note), the track is treated as four-voice texture.
- Counterpoint: a track with one voice only is not reviewed (unchanged).
- Voicing: a chord with fewer than three notes is unchanged by drop3 (nothing to drop).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer a local-key section cadence reading that reads each section (or 8-bar window when the song has no sections) in the key estimated from that section's own notes (notes-only estimate) when that estimate is defined and not tied, and reports key source `local_estimate`.
- **FR-002**: When the local estimate is undefined or tied, or when a declared key change covers the section, the local reading MUST use the key the existing MG-1985 reading would use for that section, with that reading's key source.
- **FR-003**: The existing MG-1985 section cadence reading and its JSON MUST be unchanged.
- **FR-004**: The local reading MUST use the same cadence rules (subtype, penultimate and final harmony, top note) as the MG-1985 reading; only the key choice differs.
- **FR-005**: The counterpoint review MUST split a track that sounds at most three notes at once into upper, middle and lower voices (assignment rule in Clarifications) and review the pairs upper/middle, middle/lower and upper/lower with the existing two-voice rules; the pair ids are `T:upper/T:middle`, `T:middle/T:lower` and `T:upper/T:lower` for track T.
- **FR-006**: Findings for three-voice tracks MUST name the voice pair (for example "middle and lower voices").
- **FR-007**: Tracks with four or more simultaneous notes MUST keep the existing texture finding; two-voice tracks MUST keep their existing result.
- **FR-008**: Drop3 on a chord of exactly three notes MUST lower the second and third voices from the top by an octave each (drop 2 and 3), in the MGL compiler voicing step and in the harmony chord realisation alike.
- **FR-009**: For a triad the five voicing modes MUST give five pairwise different note sets; chords of four or more notes MUST give the same drop3 notes as before.
- **FR-010**: The change to drop3 on triads MUST be recorded as an explicit version change (a plan that used DROP3 on triads sounds different), in the feature notes and the voicing documentation.
- **FR-011**: The seam-frozen cadence checkers, the key estimator and the metric registry MUST NOT change; no metric id is added.

### Key Entities

- **Local section cadence**: one row per section or window: index, label, first and last bar, key, key source (`declared`, `key_change`, `estimated` or `local_estimate`), subtype, reason, penultimate and final harmony, top note.
- **Voice pair finding**: the existing counterpoint finding plus the pair of voices it concerns.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted C song with a G section closing D7-G, the local reading reports `PAC` in G major for that section, where the global reading does not report a cadence in G (1 of 1 planted cadences found).
- **SC-002**: In the planted three-voice tracks, fifths placed in each of the three voice pairs are each reported once with the right pair (3 of 3).
- **SC-003**: For a triad, 5 of 5 voicing modes give pairwise different notes in both voicing places; for a four-note chord the drop3 notes match the previous result exactly.
- **SC-004**: The existing section cadence, counterpoint and voicing tests pass unchanged except the expectations that this feature deliberately changes (listed in the tasks).

## Assumptions

- "Section or window" uses 8-bar windows when the song has no sections, matching the fallback length the section metrics use elsewhere.
- The local reading is a separate entry point; the default report stays the MG-1985 one so existing outputs and research captures do not move.
- Carried ids from the merge plan are not in scope: the plan is not yet applied in the ledger.
