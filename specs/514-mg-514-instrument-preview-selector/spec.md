# Feature Specification: MG-514 Instrument preview selector

**Feature Branch**: `514-mg-514-instrument-preview-selector`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-514 Instrument preview selector: Expose existing FluidSynth and oscillator choices with explicit SoundFont rights. Acceptance: Missing/unapproved assets fallback visibly; no downloads."

**Dependency**: MG-513 (done in this branch). MG-294 already provides run-time loading of a user-installed FluidSynth library, SoundFont inspection, an approval manifest (license + approver + SHA-256), and an automatic fallback to the original oscillator. Today that choice is implicit: FluidSynth is used whenever it is configured and usable. This feature makes the choice explicit and visible.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval.

- Q: Under Automatic with FluidSynth configured but unusable, is the fallback shown as a warning? → A: Yes. A configuration shows intent, so the banner names the cause. Automatic with nothing configured shows a neutral note, not a warning.
- Q: Where is the source stored? → A: In the per-user settings key `audio/instrumentSource` (`automatic`, `oscillator` or `fluidsynth`) next to the existing MG-294 keys. It is never stored in the score, workspace or exports.
- Q: Can the musician pick a SoundFont from the approved list to fill the path? → A: No. Manifests store a file name and hash, not a path. The list is informational (rights). The path stays a user-chosen local file, which is then fingerprinted against the approvals.
- Q: Does selecting "FluidSynth" with an unusable configuration block playback? → A: No. Playback always works with the oscillator and the banner explains the fallback (FR-003). A blocked playback would hide the music behind a configuration problem.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose the instrument source (Priority: P1)

The musician picks how previews and playback sound: **Automatic** (FluidSynth when it is configured and usable, otherwise the original oscillator), **Original oscillator** (built in, no SoundFont), or **FluidSynth** (a user-installed library with an approved SoundFont). The choice persists across sessions and applies to the instrument preview, the main transport and candidate auditions, which share one transport (MG-512).

**Why this priority**: The acceptance gate requires explicit choices and a visible fallback.

**Independent Test**: Select "Original oscillator" with a usable FluidSynth configured. The resolution reports the oscillator, the FluidSynth library is not even loaded, and a preview is rendered with the oscillator instrument set. Select "FluidSynth" and the substitute library is used.

**Acceptance Scenarios**:

1. **Given** a usable, approved FluidSynth configuration, **When** "Original oscillator" is chosen, **Then** previews use the oscillator and the banner says the oscillator was selected.
2. **Given** "FluidSynth" is chosen and the SoundFont is not approved, **When** a preview plays, **Then** it plays with the oscillator, and a visible banner says FluidSynth was selected but cannot be used, why, and that the oscillator plays instead.
3. **Given** "Automatic" and nothing configured, **When** a preview plays, **Then** the oscillator plays and the banner states that FluidSynth is not configured. This is not shown as a failure.

---

### User Story 2 - See SoundFont rights before using it (Priority: P1)

The selector shows, for the configured SoundFont, whether it is approved and under which license and by whom (as recorded by the musician), with its SHA-256 prefix. It also lists all approved SoundFonts from the shipped and user manifests. Unapproved SoundFonts are never used, and the UI says how to approve one (review the license, record an approval).

**Independent Test**: Before an approval the rights label says "not approved". After recording an approval (license MIT, approver owner) the label shows the license, the approver and the hash prefix, and the approved list contains the SoundFont.

### Edge Cases

- A missing library file, a missing SoundFont file, an invalid SoundFont, an incomplete or old library, an unapproved SoundFont: each falls back to the oscillator with its stable cause code and a visible banner when FluidSynth was asked for (explicitly, or by Automatic with a configuration present).
- An unknown stored source value is treated as Automatic and stays visible as such.
- Duplicate approvals of the same SoundFont (same SHA-256 in two manifests) are listed once.
- An approval entry without a license or approver is never treated as approved (existing MG-294 rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer exactly three instrument sources (Automatic, Original oscillator, FluidSynth), persisted per user, with Automatic as the default (the existing behaviour).
- **FR-002**: Choosing the oscillator MUST NOT load any external library or read any SoundFont.
- **FR-003**: When FluidSynth cannot be used, playback MUST still work with the oscillator, and when FluidSynth was asked for, a visible fallback banner MUST state the cause in plain words and the stable cause code MUST be available to tests.
- **FR-004**: The rights of the configured SoundFont (approved or not, license, approver, SHA-256 prefix) and the list of approved SoundFonts MUST be shown. Rights come only from the musician's recorded approvals, never inferred.
- **FR-005**: Nothing MUST be downloaded and no network used: libraries and SoundFonts are only user-installed local files.
- **FR-006**: A source change MUST invalidate every rendered audio in the shared transport (MG-512), so that no preview keeps the old instruments.
- **FR-007**: Every new control MUST have an accessible name and be reachable by keyboard.
- **FR-008**: The decision rules MUST be Qt-free and testable in the core-only build.

### Key Entities

- **Instrument source**: automatic, oscillator or fluidsynth.
- **SoundFont rights**: name, file, SHA-256, license and approver from an approved manifest entry.
- **Source decision**: the requested source, whether FluidSynth is used, whether it fell back, the cause code and the banner text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 3 sources × {usable, not configured, unapproved, missing library} combinations produce the expected effective instrument and banner, and none of them fails playback.
- **SC-002**: With the oscillator selected, 0 external libraries are loaded.
- **SC-003**: 100% of the new controls have accessible names.
- **SC-004**: 0 network requests or downloads in the feature's code paths (no networking code added, enforced by the existing architecture and threat checks).

## Assumptions

- Tests use the existing substitute FluidSynth library (not FluidSynth, never real evidence) and a synthetic SoundFont header. Real FluidSynth with a real SoundFont stays an opt-in, owner-run check.
- The source is a per-user preference (settings), not part of the score or workspace: it changes how previews sound, not the music.
- Non-goals: bundling or downloading SoundFonts, SoundFont preset browsing (bank/program lists from the SoundFont), and per-track source selection.
