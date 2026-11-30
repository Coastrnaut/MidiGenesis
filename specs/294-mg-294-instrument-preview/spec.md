# Feature Specification: MG-294 Instrument preview

**Feature Branch**: `worktree-agent-abb196f9c6b703409` (spec directory `294-mg-294-instrument-preview`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-294 Instrument preview: Research approved FluidSynth/SoundFont or original improved synth, independent of symbolic engine. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: License review, same-instrument listening render, local speaker check separate. Use existing MidiGenesis code and preserve historical gates. Lead direction: the owner approved installing FluidSynth (LGPL) and a free General MIDI SoundFont, after license checks (2026-11-30). Build a runtime-loaded FluidSynth backend (the library is loaded from a user-configured path, no link-time dependency, the build works without it, the original oscillator stays the default when nothing is configured), settings for the library path and the SoundFont path, SoundFont approval by SHA-256 in a manifest (MG-098 gate), offline render of a composition to WAV via FluidSynth, and instrument preview in the studio (audition a track's General MIDI program; accessible names on all controls). Tests run without FluidSynth (mock, fake library, fallback) plus an opt-in real-fluidsynth test. Real render evidence of 2-3 generated pieces; audibility, quality and the local speaker check are human-only and kept separate. The product makes no network calls; nothing is downloaded or bundled by the product."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.
The owner approval of 2026-11-30 for installing FluidSynth and a free GM SoundFont is the only approval relied on.

- Q: Which SoundFont is used for the real validation, and which was rejected? → A: FluidR3_GM (MIT, Frank Wen) as packaged by Debian (`fluid-soundfont-gm` 3.1-5.3, the Debian 13 stable package, verified against the Debian-published SHA-256). GeneralUser GS was reviewed and not used: its license grants use but states the origin of some samples is uncertain, which is not a clear enough license for this gate.
- Q: How is a user-installed SoundFont approved without bundling it? → A: A user-local manifest (`soundfonts.json` in the per-user application data directory, same schema as the shipped MG-098 manifest) receives an entry when the user explicitly records approval in the backend settings (license and approver fields required); the shipped manifest stays empty. Approval binds to the SHA-256, so a changed file is no longer approved.
- Q: What does the preview play? → A: Default "phrase" mode: a two-bar ascending arpeggio plus a held chord (melodic tracks) around the median pitch of the track (role default when the track is empty), at 100 BPM, velocity 90; drum tracks play up to four distinct drum keys used by the track (or kick/snare/hat defaults). Alternative "excerpt" mode: the track's own notes in its first four bars, soloed. Both use the track's channel and program; a program chosen in the preview controls overrides the track program for that preview only until applied.
- Q: How is "same instrument" defined and checked? → A: Instrument identity = (backend instrument set string, MIDI channel, bank, program); bank is 128 on the GM drum channel (index 9) and 0 otherwise. Preview and full render must produce equal identities for the track; checked in tests for both backends and recorded in the real evidence.
- Q: How is the opt-in real test enabled? → A: CMake cache variables `MIDIGENESIS_FLUIDSYNTH_LIBRARY`, `MIDIGENESIS_SOUNDFONT` and `MIDIGENESIS_SOUNDFONT_MANIFEST` (empty by default); when all three are set the test `real_fluidsynth.render` is registered with label `real-fluidsynth`. The default configuration does not register it, and the full suite never needs FluidSynth.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Render a composition with an approved SoundFont (Priority: P1)

A user who has installed FluidSynth and a General MIDI SoundFont on their own machine points MidiGenesis at the
library file and the SoundFont file. If the SoundFont's fingerprint matches an approved manifest entry and the
library is a usable FluidSynth, renders and WAV exports use those sampled instruments instead of the built-in
oscillator; every render report names the instrument set that was used (library version and SoundFont
fingerprint). When anything is missing, unapproved or broken, MidiGenesis keeps working with the original
oscillator and says why.

**Why this priority**: This is the round-1 MG-098 promise (optional FluidSynth with approved SoundFonts and a
safe fallback) made real; preview and evidence depend on it.

**Independent Test**: with a substitute library that implements the same entry points (no FluidSynth
installed), configure paths and an approved fingerprint; a render reports the substitute instrument set and
produces non-silent audio; remove the approval, break the library path or the file, and the render reports the
oscillator with a specific reason.

**Acceptance Scenarios**:

1. **Given** no library or SoundFont is configured, **When** the user renders or previews, **Then** the original oscillator is used and the reason "not configured" is reported (unchanged default).
2. **Given** a configured library and an approved SoundFont, **When** the user exports a WAV, **Then** the WAV is rendered by the configured library and the report names its version and the SoundFont fingerprint.
3. **Given** a SoundFont whose fingerprint has no approved manifest entry, **When** a render is requested, **Then** the oscillator is used and the reason names the unapproved fingerprint; the SoundFont is never loaded.
4. **Given** a library path that does not exist, is not a library, or lacks required entry points, **When** a render is requested, **Then** the oscillator is used with a specific reason and nothing crashes.
5. **Given** muted or soloed tracks, **When** rendering with either backend, **Then** mute and solo are respected identically.

---

### User Story 2 - Audition a track's instrument in the studio (Priority: P1)

While editing, the user picks a track, sees its General MIDI program, may pick a different program to try, and
presses "Preview instrument". The studio plays a short phrase in that track's register (or the track's own
opening notes) using exactly the same backend, SoundFont, channel and program that the full render would use, so
what is heard in preview matches the export. A status line shows which backend is active and why.

**Why this priority**: The feature's name and its acceptance "same-instrument listening render".

**Independent Test**: with the oscillator only, and again with the substitute library, previewing a track yields
an instrument identity (backend, bank, program, channel) equal to that track's identity in the full render; all
controls have accessible names; the program change through the preview controls is an undoable edit of the
track.

**Acceptance Scenarios**:

1. **Given** a composition with several tracks, **When** the user selects a track and presses Preview instrument, **Then** a short preview is rendered with that track's channel and program and starts playing; Stop ends it.
2. **Given** the preview and the full render use the same configuration, **When** their instrument identities are compared for that track, **Then** they are identical.
3. **Given** a drum track (General MIDI channel 10), **When** previewed, **Then** the preview plays the drum notes the track actually uses on the drum channel, not a melodic phrase.
4. **Given** the user chooses another program in the preview controls and applies it, **When** the document is inspected, **Then** the track program changed as one undo step and an undo restores it.
5. **Given** keyboard or screen-reader use, **When** the preview panel is inspected, **Then** every interactive control has a non-empty accessible name.

---

### User Story 3 - License review and honest real-validation evidence (Priority: P1)

The owner needs to see that FluidSynth and the SoundFont were checked before use: source URL, version, license,
file size and SHA-256, recorded in the project's license register, with both listed as optional, user-installed
and not distributed. The owner also needs proof that real rendering happened on this machine: 2-3 generated
pieces rendered with the real library and SoundFont, with durations, peak and RMS levels, non-silence and hashes,
while listening quality and the local speaker check stay marked as human-only and not done.

**Why this priority**: The acceptance names "License review" explicitly and the gate requires separate real
validation without fake passes.

**Independent Test**: the license register, dependency list and third-party notices name both components with
license and fingerprint; the SBOM and governance checks still pass; the evidence directory holds the render
report with the required fields and a separate human-check record marked pending.

**Acceptance Scenarios**:

1. **Given** the repository, **When** the SBOM and governance checks run, **Then** they pass and no SoundFont, library or license-incompatible text is in the source tree or package.
2. **Given** the opt-in real test is enabled with configured paths, **When** it runs, **Then** it renders real audio through FluidSynth and reports non-silent output; when it is not enabled, the default suite neither runs it nor needs FluidSynth.
3. **Given** the evidence directory, **When** reviewed, **Then** it lists library and SoundFont versions and SHA-256, and for each piece the WAV SHA-256, duration, peak dBFS, RMS dBFS and a non-silent flag; the speaker check is listed as pending human validation.

### Edge Cases

- SoundFont file missing, unreadable, empty, larger than the size bound, or not a RIFF `sfbk` file: oscillator with a reason; no load attempt.
- SoundFont replaced after approval (fingerprint changes): no longer approved; oscillator with a reason.
- Library loads but reports a version below 2.0 or the SoundFont load fails: oscillator with a reason; library is released.
- Library path relative, empty or pointing at a directory: refused with a reason.
- Composition longer than the render bound, or an invalid sample rate: the same errors as the oscillator path.
- Track with no notes: preview uses a register-appropriate default phrase for its role.
- Two tracks sharing a channel with different programs: the render report lists the conflict; identity is per track.
- Preview requested while playback runs: playback stops first; one audio stream at a time.
- Write failures never leave a partial WAV in place of an earlier valid file (existing atomic write).
- No audio output device: the preview render still succeeds and the status reports that no device is available.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST work, build and pass its default tests with no FluidSynth and no SoundFont present; the original oscillator remains the default instrument set.
- **FR-002**: The sampled backend MUST be enabled only by the user configuring both a library file path and a SoundFont file path; the library MUST be loaded at run time from that absolute path only (no search of other directories for the library itself), and released when no longer used.
- **FR-003**: A SoundFont MUST be used only when its SHA-256 matches an approved manifest entry (license, approver and fingerprint present, MG-098 rules); the shipped manifest stays empty and user approvals are recorded in a user-local manifest by an explicit user action.
- **FR-004**: Every fallback MUST state a specific reason, one per cause: not configured, library missing, library load failed, entry points missing, version unsupported, SoundFont missing, SoundFont invalid, SoundFont unapproved, SoundFont load failed (9 causes).
- **FR-005**: Offline render and WAV export MUST be available with the sampled backend, honoring sample rate, tail, render bound, mute and solo, and track channel and program; the report MUST name the instrument set (library version and SoundFont fingerprint prefix).
- **FR-006**: The instrument preview MUST render a short phrase (or the track's own opening excerpt) with the same backend, channel, bank and program as the full render, and expose an instrument identity that is equal for preview and full render.
- **FR-007**: The studio MUST provide preview controls (track, program, mode, preview, stop, apply program) and backend settings (library path, SoundFont path, approval fields, status), each with an accessible name; settings persist across sessions.
- **FR-008**: Changing a track's program from the preview controls MUST be one undoable document edit and MUST respect track locks.
- **FR-009**: The product MUST make no network connections and MUST NOT download, install or bundle FluidSynth or any SoundFont; the package audit MUST keep failing on any shipped SoundFont.
- **FR-010**: Tests MUST cover the sampled backend with a mock entry-point table and a substitute library (no FluidSynth), all fallback reasons, and an opt-in real test labelled `real-fluidsynth` that is registered only when paths are configured.
- **FR-011**: The license register, dependency list and third-party notices MUST record FluidSynth (LGPL-2.1-or-later, dynamically loaded, user-installed, not distributed) and the chosen SoundFont license with source, version, size and SHA-256.
- **FR-012**: Real-validation evidence MUST record 2-3 real renders (versions, WAV SHA-256, durations, peak/RMS, non-silent) and MUST keep audibility, quality and the local speaker check as separate pending human validation.
- **FR-013**: The instrument identity MUST be (instrument set, channel, bank, program) with bank 128 on the drum channel (index 9) and 0 otherwise; the preview phrase MUST be deterministic (same composition and track give the same preview notes).

### Key Entities

- **Sampled backend configuration**: library path, SoundFont path, gain; persisted per user; the user-local approval manifest path is derived from the per-user application data directory.
- **SoundFont approval**: name, file name, license, SHA-256, approver, approval date; in the shipped or user-local manifest.
- **Backend choice**: the backend in use plus the fallback reason.
- **Instrument identity**: backend instrument set, channel, bank, program for one track.
- **Render report**: path, sample rate, seconds, peak, RMS, clipped samples, instrument set.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the default test suite passes on a machine without FluidSynth, in Debug, Release and the core-only build.
- **SC-002**: Each of the 9 fallback causes in FR-004 is exercised by a test and yields the oscillator with its own reason.
- **SC-003**: For every track of a reference composition, preview identity equals full-render identity under both backends (0 mismatches).
- **SC-004**: 2-3 generated pieces rendered with the real library each produce non-silent audio (peak above -60 dBFS) with duration equal to the composition length plus tail within 10 ms.
- **SC-005**: Every interactive control in the preview and backend-settings area has a non-empty accessible name (0 missing).
- **SC-006**: License review records exist for both components with source, version, license, size and SHA-256 (2 of 2), and the SBOM/governance checks pass.

## Assumptions

- Owner approval (2026-11-30) covers installing FluidSynth (LGPL) and a free General MIDI SoundFont after license checks; the developer downloads them outside the repository and the product never does.
- The user-local manifest is the approval mechanism for user-installed SoundFonts; the shipped manifest remains empty (MG-098 historical test preserved).
- The CLI stays core-only and keeps the oscillator; sampled rendering is offered by the studio and Qt-side tools.
- Audibility, sound quality and the local speaker check are human-only validations, recorded as pending.
- Paths with non-ASCII characters may not be accepted by the library on Windows; this is documented as a limitation.
