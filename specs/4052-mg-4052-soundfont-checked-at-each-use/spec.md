# Feature Specification: A sound file changed after its approval is not played or exported unnoticed

**Feature Branch**: `fix/mg-4052-soundfont-check`
**Created**: 2026-12-22
**Status**: Draft
**Ledger id**: MG-4052 (predecessor MG-1347: approval follows the content)
**Input**: Re-check of MG-1347 (MidiGenesis-tmp/rechecks/MG-1347.md, gap G1). The studio checks the SoundFont only when it
starts and when the person presses Apply, records an approval or changes the instrument source. Preview, song play, the
mixer meters, key audition, the instrument browser and the export with audio keep using that result. A SoundFont that is
replaced on disk after its approval, with the window still open, is therefore played and exported, and the exported
sound record names the old file's fingerprint and licence. Gap G2: an approved file deleted after the check, and a file
replaced while it is being read, have no test.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: Where does the person see the fallback when the Instrument preview panel is hidden behind another tab? → A: In two
  places: the panel's fallback banner (warning sign and text, never colour alone), set before the sound source is loaded,
  and the status line of the action itself as the sound starts (Play names the oscillator and the cause, as MG-2300 does;
  Preview names the oscillator in the panel status).
- Q: May audio that was already rendered from the approved file be replayed after the file changed? → A: Yes: audio
  rendered before the change came from the reviewed file. A changed result clears every rendered and cached audio, so
  nothing new is rendered from the changed file and the next render uses the oscillator.
- Q: While the oscillator is in use because the file was not approved, is the file checked again at each use? → A: Yes, the
  same check, so a file put back exactly as approved (or approved in the panel) is used with FluidSynth at the next use
  (FR-003); a configuration without FluidSynth or without a SoundFont is not checked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A replaced sound file is not played (Priority: P1)

The person approves a SoundFont, presses Apply and previews an instrument with it. Later, with the studio still open, the
file on disk is replaced by another one (by the person or another program). The next Preview, Play, key audition or
instrument-browser audition does not use the replaced file: the studio falls back to its own oscillator instruments and
the visible banner says why (the SoundFont is not approved) before any sound is made.

**Why this priority**: approval is a rights check; a file that nobody reviewed must not be played as if it were approved.

**Independent Test**: In the studio (offscreen, the substitute FluidSynth library), approve a synthetic SoundFont, Apply,
replace the file on disk with another synthetic SoundFont, then press Preview, Play, a key audition and an instrument
audition; each uses the oscillator, and the banner and the status name the fallback before the transport plays.

**Acceptance Scenarios**:

1. **Given** an approved SoundFont in use, **When** the file is replaced on disk and the person presses Preview,
   **Then** the preview uses the oscillator, the banner shows "not approved" with the new file's fingerprint, and the
   status says the oscillator is used.
2. **Given** the same replaced file, **When** the person presses Play for the song, makes a key audition or auditions an
   instrument in the browser, **Then** each uses the oscillator and the banner is shown before it plays.
3. **Given** the replaced file is put back exactly as approved, **When** the person previews again, **Then** FluidSynth with
   the approved SoundFont is used again (no new approval needed).
4. **Given** an approved SoundFont that is deleted after the check, **When** the person previews, **Then** the oscillator
   is used with the reason that the SoundFont is missing; it is never treated as approved from memory.

---

### User Story 2 - The export names only the sound file it used (Priority: P1)

The person exports a bundle with audio after the approved SoundFont was replaced on disk. The audio is made with the
oscillator, and the exported sound record names the oscillator, never the old SoundFont's fingerprint or licence.

**Why this priority**: the rights record of an export must be true; a record that names a reviewed file for audio made with
another file is false.

**Independent Test**: The same studio set-up; after the replacement, export a bundle with audio through the studio's
export and read its sound record.

**Acceptance Scenarios**:

1. **Given** an approved SoundFont that was replaced on disk, **When** the person exports a bundle with audio, **Then** the
   audio is made with the oscillator and the exported record names neither the old fingerprint nor its licence.
2. **Given** the approved SoundFont unchanged, **When** the person exports, **Then** the record names its fingerprint and
   licence as before.

---

### User Story 3 - The check is shown to matter (Priority: P2)

A planted variant that keeps the earlier result (no check at the time of use) lets the replaced file through, so the test
fails without the fix.

**Independent Test**: The same journey with the check at the time of use switched off in the test only; the replaced file
is used or the record names the old fingerprint, and the test oracle reports it.

**Acceptance Scenarios**:

1. **Given** the planted variant, **When** the journey of User Story 1 runs, **Then** the oracle reports at least one use of
   the replaced file.

### Edge Cases

- The file is replaced while it is being read: MG-1347's rule (the read result is not remembered) is unchanged; there is
  no way to time a replacement inside one read from the studio, so it keeps MG-1347's reading-only evidence.
- An unchanged file costs only a look at its size and times on each use; it is not read again (MG-1347's settled rule).
- The person changes nothing for a long time: no check runs in the background; the check runs only when sound is about to
  be made or exported.
- The oscillator was already in use without FluidSynth or without a SoundFont: nothing is checked and nothing changes. Not
  approved: the file is checked at each use, so a file approved or put back is picked up at the next use.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before each instrument preview, song play or paused load, mixer meter measurement, key audition, instrument
  browser audition, export with audio and export-assistant render, the studio MUST check the SoundFont it uses again, with
  the settings last applied (a path typed in the panel but not applied does not change what plays).
- **FR-002**: When the file no longer has the approved fingerprint, or is missing, the studio MUST use the oscillator for
  that use and every later one until the file is approved again or put back. The visible fallback banner (with the
  reason) MUST be shown before any sound is made, that is before the sound source is loaded or played, and the action's
  status names the oscillator as it starts; every rendered and cached audio of the old result is cleared.
- **FR-003**: A file put back exactly as approved MUST be used with FluidSynth again at the next use, without a new
  approval.
- **FR-004**: The exported sound record MUST name only the sound source that made the audio: after a replacement it names
  the oscillator, never the old fingerprint or licence.
- **FR-005**: An unchanged file MUST NOT be read again at each use (one look at its size and times).
- **FR-006**: A file deleted after the check MUST give "SoundFont missing" at the next use, never an approval from
  memory.
- **FR-007**: The approval manifest is never changed by a check; nothing is downloaded and nothing is sent.
- **FR-008**: The tests MUST go the person's way: the studio window (offscreen) with its own panels and actions, synthetic
  SoundFonts and the substitute FluidSynth library; a planted variant without the check at the time of use MUST fail.

### Key Entities

- **SoundFont approval**: a reviewed file's fingerprint (SHA-256), licence and approver (MG-294, MG-1347).
- **Backend result**: the sound source the studio uses now (FluidSynth with a SoundFont, or the oscillator), with the
  reason and the banner text.
- **Sound record**: the part of an export that names the sound source, the SoundFont's file name, fingerprint and licence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a replacement, 5 of 5 uses (preview, play, key audition, instrument audition, export) use the oscillator,
  each with the banner shown before it plays.
- **SC-002**: 0 exported records name a fingerprint that was not the file rendered.
- **SC-003**: Putting the approved file back restores FluidSynth at the next use in 1 of 1 tries.
- **SC-004**: The planted variant fails 1 of 1.
- **SC-005**: The existing instrument preview, FluidSynth loader and export tests pass unchanged.

## Assumptions

- The substitute FluidSynth library of the existing tests stands in for a real one; no real SoundFont is used.
- A replacement during the few seconds of one render is not detected: the check runs at the start of each use, and the
  person replacing the file during that render is out of scope.
- The check uses MG-1347's fingerprint rule unchanged (size, times, the 2-second window).
- No new menu item, setting, file format or command is added.
