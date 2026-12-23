# Feature Specification: Theme recurrence respects the theme track's entry energy

**Feature Branch**: `feat/g-theme-findings`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3844: the song engine's theme recurrence states the main theme on the theme track in the theme sections even where the section's energy is below that track's minimum energy (19 sections in 17 profiles, found by MG-2964), against the genre profile's entry rule. Make it respect the threshold. Default songs change; list every changed default song and golden with its old and new hash, prove only theme-track notes in the named sections changed. AC-1: no default song plays the theme track below its entry energy; every changed default song and golden is listed with its new hash; a planted early theme is caught."

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Are the theme sections re-chosen without the quiet sections (so the theme moves elsewhere), or are the quiet
  statements dropped? → A: Dropped. The theme sections and every random choice stay as before, so the statements at or
  above the threshold are unchanged; only the notes that would sound below the threshold are left out. Re-choosing would
  change other sections too and break FR-003.
- Q: What does the song report say? → A: The existing note "theme ... recurs in N sections" counts only the sections
  that keep their statement, and one note per dropped section names it ("theme not stated in <section>: energy below the
  <track> entry energy"). Report notes are not part of the MIDI.
- Q: What name has the switch for the earlier route? → A: `themeBelowEntryEnergy` (request field), off for a request
  built in code, so a new song gets the new rule. No CLI flag: it exists for reproduction and the proof.
- Q: How does a request stored before MG-3844 replay? (owner rule "new songs only", set for the MG-1544 guard, relayed
  by the lead on 2026-12-21) → A: By the earlier route, byte-identically. A stored request (package manifest request,
  song metadata `request`, campaign job) records the new rule as the key `themeEntryEnergy: true`; a missing key means
  the earlier route (`themeBelowEntryEnergy = true`). Only newly created requests get the new rule. The key
  `themeBelowEntryEnergy` is not written, and reproduction has no fallback: the stored request alone decides the route.
- Q: Are the theme sections chosen only among sections at or above the entry energy, so a song keeps 3 statements?
  → A: Not in MG-3844: that re-chooses statements at or above the threshold (against FR-002 and FR-003) and goes to a
  separate id.
- Q: Which goldens are compared? → A: Every test of the areas that compose songs (CTest names containing generat, song,
  genre, preset, package, repro, golden, recipe, cli. or mgl) whose expected file or hash changes; each is listed with
  old and new value in `converge.md` of this folder.
- Q: At which step are the notes left out? → A: Last, after humanization and the note ids: humanization draws its random
  values note by note along the track, so leaving notes out earlier would shift every later note of the theme track, and
  later ids of every track. A note belongs to the section its start falls in, a note up to 1/8 beat early counting for the
  next section (the MG-2964 rule).
- Q: What happens with a lyric (opt-in MG-1613)? → A: The first verse, which holds the lyric, is left as placed.

## What already exists

- Every role of a genre profile has a minimum energy: the song engine leaves a role out of a section whose energy is
  below it (MG-250), and MG-2964 checks that each role rests below its threshold and enters at or above it.
- The theme recurrence then states the song's main theme on the theme track (the first lead role, else the first role
  that is neither drums nor bass) in the theme sections (energy at least 0.75, or type breakdown, a, chorus or bloom,
  filled to three in song order), whatever that track's minimum energy. MG-2964 recorded this as its one declared
  exemption: 19 sections in 17 profiles hold a theme statement below the theme track's threshold.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The theme track waits for its entry energy (Priority: P1)

A person generates a song from a genre profile. The lead (theme) track enters where the profile says it enters: it no
longer plays the main theme in a quiet intro or breakdown whose energy is below the track's minimum energy. The theme
still recurs in every theme section at or above that energy.

**Why this priority**: the profile's entry rule shapes the song's build; a lead stating the theme in a quiet intro
contradicts the profile.

**Independent Test**: `core.mg3844_theme_entry_energy` composes every profile's default song (seed 1) and finds no
theme-track note in a section below the track's minimum energy.

**Acceptance Scenarios**:

1. **Given** each genre profile's default song, **When** it is composed, **Then** no theme-track note starts in a
   section whose energy is below that track's minimum energy (a note up to 1/8 beat early counts for the next section,
   as in MG-2964).
2. **Given** a default song whose theme sections are all at or above the theme track's threshold, **When** it is
   composed, **Then** it is byte-identical to before.
3. **Given** a default song with a theme section below the threshold, **When** it is composed, **Then** compared with
   the earlier route, every other track is identical and the theme track differs only by the theme notes removed from
   the sections below its threshold; nothing else changes.

---

### User Story 2 - Every change is listed (Priority: P1)

A maintainer sees, for every default song and every golden that changed, the old and the new hash, and which sections
of which theme track lost their theme notes; songs made by the earlier route can still be reproduced.

**Why this priority**: changing default songs is only acceptable when each change is named (owner rule).

**Independent Test**: the check prints one line per changed profile (profile, track, sections, notes removed, old and
new MIDI hash); the evidence file lists the same plus each changed golden.

**Acceptance Scenarios**:

1. **Given** the 59 profiles, **When** the check runs, **Then** it prints the changed profiles, and their count equals the
   count of profiles whose earlier-route song has at least one theme-track note in a section below the threshold.
2. **Given** a song package or stored request written before this change (no `themeEntryEnergy` key), **When** it is
   reproduced or regenerated, **Then** it is rebuilt by the earlier route and the reproduction reports identical canonical
   MIDI; a request made now is stored with `themeEntryEnergy: true` and replays by the new route.

---

### User Story 3 - A planted early theme is caught (Priority: P2)

**Independent Test**: the check adds one theme-track note into a section below the threshold of a composed song and
sees the entry check reject it, naming the track and section.

**Acceptance Scenarios**:

1. **Given** a composed default song with one planted theme-track note in a section below the threshold, **When** the
   entry check runs, **Then** it is rejected.

### Edge Cases

- A theme track with minimum energy 0: nothing changes.
- A theme section whose energy equals the threshold: the theme stays (at or above enters).
- A section that the arrangement already excludes for the track: unchanged (MG-251 already removes it).
- Theme reuse (opt-in MG-1543, off in every default song) copies notes of an earlier section of the same type; it copies
  what the theme track holds after this change. FR-001 governs the theme statements; a reuse copy keeps the MG-1543 rule.
- Songs from explicit role specs (recipes) and AI plans follow the same rule: their roles' minimum energy applies.
- Stored songs (projects, packages, MIDI files) are never re-composed by this change.
- With a lyric (opt-in), the lyric's verse keeps its notes even below the threshold.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The theme recurrence MUST NOT place a theme-track note in a section whose energy is below the theme
  track's minimum energy.
- **FR-002**: Theme statements in sections at or above the threshold MUST stay exactly as before (same notes, same order
  of random choices).
- **FR-003**: Every other track, and every note of the theme track outside the sections below its threshold, MUST stay
  byte-identical.
- **FR-004**: New songs only (owner rule of MG-1544): a request built in code MUST get the new rule; a stored request
  MUST record it as `themeEntryEnergy: true`, and a stored request without that key (every request written before
  MG-3844) MUST replay by the earlier route, byte-identically. The earlier route MUST stay available as the request
  switch `themeBelowEntryEnergy`.
- **FR-005**: The check MUST list every changed default song with its old and new hash, its theme track and the sections
  that changed; the evidence MUST list every changed golden file with old and new hash.
- **FR-006**: The check MUST reject a planted theme-track note in a section below the threshold.
- **FR-007**: The change MUST NOT touch the CHART lock (lock-r2) or Music's folders; a CHART-read metric that changes on
  a pinned file MUST be named in the evidence.

### Key Entities

- **Theme track**: the first lead role of a song, else the first role that is neither drums nor bass.
- **Theme sections**: the sections chosen for the theme statement (rule above).
- **Entry energy**: the theme track's minimum energy in its profile or role spec.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 theme-track notes below the entry energy across all 59 default songs (was 19 sections in 17 profiles).
- **SC-002**: 100% of changed default songs listed with old and new hash; 0 changes outside the theme track's sections
  below its threshold.
- **SC-003**: 1 of 1 planted early theme rejected; 1 of 1 request stored without the key replays the old notes, and a
  new request is stored with the key and replays the new notes.
- **SC-004**: `core.mg3844_theme_entry_energy` and `core.genre_profiles.blocks_and_energy_entry` pass; every golden that
  changes is updated with its old and new hash named.

## Assumptions

- The MG-2964 check stays unchanged; its declared exemption is simply no longer used (0 theme statements below threshold).
- Default song = `profileRequest(profile, 1)` with humanization on, as in MG-2964.
- Predecessor MG-2964 is gated on a batch; this change is a new id because it changes passed behaviour.
