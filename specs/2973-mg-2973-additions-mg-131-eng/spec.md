# Feature Specification: Audiovisual packages from a batch config, and the alignment refusal tested (MG-2973)

**Feature Branch**: `feat/r7-g090-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Rule-8 additions to the passed MG-131 (audiovisual package aligned within one sample) from the full review:
AC-1 batch generation from a JSON config [r8_covered R-IDEA-6320]; AC-2 the refusal when the first rendered onset is
more than one sample off, and the atomicity of a refused export, are not tested [research_a R-IDEA-6324].

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is a reversible lead decision with the conservative option.

- Q: When is the audiovisual package written relative to the item's bundle? → A: After the bundle succeeds; if the bundle is refused, no package is attempted and the item fails as today.
- Q: What happens if `"av"` holds something other than true or false? → A: Only the JSON value true asks for the package; any other value is treated as absent, so an old config never starts rendering audio by accident.
- Q: Does the audiovisual package also get the visual feed of the midigenesis av command? → A: No. The batch writes the MG-131 package only; the feed stays with the `av` command.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask a batch for audiovisual packages (Priority: P1)

A person who already makes many songs from one `midigenesis.batch` config wants the MG-131 audiovisual package for
some of them, without exporting each song by hand.

**Why this priority**: it is the open acceptance AC-1 and the visible change.

**Independent Test**: run the midigenesis batch command on a config whose items mix `"av": true` and no field; read the output
folder.

**Acceptance Scenarios**:

1. **Given** a config item with `"av": true`, **When** the batch runs, **Then** next to the item's bundle a folder
   `<item name>_av` holds composition.mid, preview.wav, visual_events.json and av_manifest.json, and the manifest
   reports a largest alignment error of at most one sample.
2. **Given** an item without the field (or `"av": false`), **When** the batch runs, **Then** no audiovisual folder is
   written and the item's bundle files are byte-identical to the bundle the batch writes today.
3. **Given** an item asking for the package whose package is refused (for example, its folder already exists), **When**
   the batch runs, **Then** the item is counted as failed, the batch exits 6, the refusal names the item and its
   reason, and no new audiovisual folder appears.

---

### User Story 2 - A misaligned or broken export is refused and leaves nothing (Priority: P1)

A maintainer wants proof that the export refuses audio whose first sound sits more than one sample away from the
declared onset, and that every refused export leaves the parent folder exactly as it was.

**Why this priority**: AC-2; the guard exists but has no test.

**Independent Test**: export a small synthetic song with the audio delayed by 0, 1 and 2 frames through a test-only
option, and with a planted failure after each written file; list the parent folder after each.

**Acceptance Scenarios**:

1. **Given** a delay that brings the measured error to 2 samples (2 frames minus the undelayed export's error e0, which
   is at most one sample; the built-in synthetic renderer measures e0 = 1, so 1 frame), **When** the package is
   exported, **Then** it is refused with the code `av.alignment` and a message naming the error in samples (2).
2. **Given** a delay that brings the error to exactly 1 sample (1 frame minus e0), **When** the package is exported,
   **Then** it is written (the tolerance boundary) and reports an error of exactly one sample; a delay of 0 gives the
   same files as an export without the option.
3. **Given** any refused export (misaligned, or a planted failure after composition.mid, preview.wav or
   visual_events.json), **When** it returns, **Then** neither the target folder nor its staging `.partial` folder
   exists and the parent folder's listing equals the listing before the call.

### Edge Cases

- An item name that is not a plain file name (for example `../escape attempt`) is made safe as the bundle is today; the
  audiovisual folder uses the same safe name with `_av`.
- A song with no notes: the package has no first-onset point and is not refused for alignment (unchanged behaviour).
- The test-only delay is never set by any command; with it unset (or negative, treated as 0) the export is byte-identical to today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A `midigenesis.batch` item MAY carry `"av": true`; the batch then also writes the MG-131 audiovisual
  package for that item into the batch folder as `<safe item name>_av`, rendered with the built-in synthetic
  instrument set (no SoundFont), after the item's bundle succeeds; only the JSON value true asks for it.
- **FR-002**: Items without the field, or with `"av": false`, behave exactly as today: same files, same bytes.
- **FR-003**: A refused audiovisual package counts its item as failed (batch exit 6, a line naming the item, the
  refusal code and message) and leaves no new folder for it; other items continue.
- **FR-004**: The audiovisual export options gain a test-only delay of N frames applied to the rendered audio before
  the alignment check; it defaults to 0 and no command sets it.
- **FR-005**: With a delay above one sample, the export is refused with `av.alignment` and a message stating the error
  in samples; with a delay of one it is written; with 0 the result equals an export without the option.
- **FR-006**: Every refused export, whatever the cause, leaves neither the target nor the staging folder; the parent
  folder listing is unchanged.
- **FR-007**: Existing goldens and the MIDI export bytes of existing projects stay unchanged.

### Key Entities

- **Batch item**: name, preset, seed, form, guardPadBass, and now `av` (true/false, default false).
- **Audiovisual package**: the four files of MG-131 and their manifest with the alignment report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A batch of 3 items (2 asking for the package) writes exactly 2 audiovisual folders of 4 files each, every
  manifest reporting an alignment error of at most 1 sample.
- **SC-002**: The bundle files of items without the field have 0 differing bytes against a batch run without any
  `av` field.
- **SC-003**: Delays 0, 1, 2 give written, written, refused; 4 planted refusals (delay 2 and 3 planted failures) leave
  0 new entries in the parent folder.
- **SC-004**: A refused package in a batch gives exit 6 and 0 new audiovisual folders for that item.

## Assumptions

- "Batch generation from a JSON config" means the existing the midigenesis batch command config, extended per item; the studio
  command family's batch mode (another slot) is not touched.
- The synthetic renderer is the only audio source; no renderer or SoundFont is downloaded.
- MG-131's package layout, manifest schema and version are unchanged.
