# Feature Specification: MG-524 Export assistant

**Feature Branch**: `524-mg-524-export-assistant`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-524 Export assistant: Guide full MIDI, individual tracks, stems metadata and audio previews. Acceptance: Existing production export reused, explicit path/overwrite behavior."

**Dependency and seams**: This feature depends on MG-523, on the MG-295 production MIDI export (song, one MIDI file per track, stem metadata and a DAW import checklist, written through a staging folder), and on the MG-294 instrument source used for audio. The assistant guides the musician through what to export and where. It produces the MIDI files and stem metadata by calling the existing production export unchanged. Writing is explicit, and nothing is overwritten without a confirmation that names the files. The song is never changed.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults under the worktree agent rules. None of them is an owner approval.

- Q: How does the assistant reuse the production export when that export refuses an existing destination? → A: It calls `exportProductionMidi` unchanged, into a fresh staging parent inside the chosen folder (`.<name>.assistant-<token>/`). From there it copies the selected files to the destination. Each replaced or new file is written atomically. The staging folder is always removed afterwards. The production export's own refusal to overwrite is therefore preserved, and its bytes are reused exactly.
- Q: Where are audio previews written and how are they named? → A: Song: `audio/<name>.wav`. Each non-empty track: `audio/NN-<track>.wav`, named the same as its MIDI stem. They are rendered with the selected instrument source (the MG-294 backend), at 44.1 kHz in 16-bit stereo. Each track is rendered soloed, with the song's mute state ignored for that track.
- Q: What does the overwrite confirmation say and what is its default? → A: The title is "Replace existing files?". The text names every file that would be replaced, and the buttons are "Replace files" and "Cancel", with Cancel as the default (S606). When no planned file exists, no confirmation is shown (S607).
- Q: Are the choices remembered? → A: The four item flags and the last folder are stored in the per-user settings (`export/assistant/*`). They are not stored in the song.
- Q: Which name is used by default? → A: The song title, made file-safe the same way the production export does it. "Untitled" is used when the title is empty.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose what to export and see every file before writing (Priority: P1)

The musician opens File > Export assistant. They tick what they want:

- the full song as MIDI;
- one MIDI file per track;
- stem metadata, with the DAW import checklist;
- audio previews: a WAV of the song and of each track.

They then choose a folder and a name. Before anything is written, the assistant lists every file it will create, with its path relative to the destination.

**Why this priority**: This is the core of the feature. A musician who sees the full list before committing can catch a wrong folder or missing items before any file exists.

**Independent Test**: For a song with 3 non-empty tracks, ticking all four items lists:

- `<name>.mid`;
- 3 files `stems/NN-<track>.mid`;
- `stems.json` and `daw_import_checklist.md`;
- `audio/<name>.wav` and 3 files `audio/NN-<track>.wav`.

Nothing is written until Export is chosen.

**Acceptance Scenarios**:

1. **Given** a song and default choices (song MIDI, track MIDI, stem metadata), **When** the assistant opens, **Then** the plan lists the song file, one file per non-empty track, and the two metadata files.
2. **Given** the audio previews item is ticked, **Then** the plan adds a song WAV and one WAV per non-empty track.
3. **Given** all items are unticked, **Then** Export is unavailable and the plan says that nothing is selected.

---

### User Story 2 - Export reuses the production export (Priority: P1)

Export writes the selected files. The MIDI files and stem metadata are exactly what File > Export production MIDI writes for the same song and name, byte for byte. Audio previews are rendered with the selected instrument source.

**Why this priority**: The acceptance requires that the existing production export is reused, and that requirement is met only if the outputs are byte-identical.

**Independent Test**: Export a song with the assistant (MIDI items only), and export the same song with the MG-295 production export. Every file has the same bytes. The audio previews are valid 16-bit WAV files of the song's length.

---

### User Story 3 - Explicit destination and overwrite behaviour (Priority: P1)

The destination is `<folder>/<name>/` and is always shown in full. If any planned file already exists, the plan marks it "will be replaced", and Export asks for confirmation that names those files. The default answer is to cancel. Cancelling writes nothing. Confirming replaces only those files. Files in the folder that are not in the plan are never touched. When no planned file exists, Export writes without asking.

**Why this priority**: The acceptance names explicit path and overwrite behaviour.

**Independent Test**:

- Export once.
- Export again with a confirmation that declines: every file is unchanged (same modification content) and the result says it was cancelled.
- Export again with a confirmation that accepts: the files are replaced.
- An unrelated file placed in the folder survives both exports.

---

### User Story 4 - Keyboard and assistive access (Priority: P2)

The assistant is a single dialog in which every control can be reached and named. Its plan list can be read by a screen reader. The File menu command has a unique access key and is listed in the keyboard reference.

### Edge Cases

- **Empty song** (no notes): Export is refused with the production export's reason, and nothing is written.
- **Folder does not exist**: the plan says the folder must exist; Export is refused.
- **Name with characters that are not allowed in file names**: the name is made safe the same way the production export does it, and the shown plan uses the safe name.
- **Muted tracks**: they are included as stems, like the production export defaults.
- **Empty tracks**: no stem and no WAV.
- **Audio render failure**: the MIDI files are still written, and the result reports the audio failure. Nothing half-written is left behind, because each file is written atomically.
- **Destination folder exists but holds none of the planned files**: no confirmation is needed.
- **Export of a very long song**: the audio previews respect the renderer's maximum length (30 minutes) and report a refusal beyond it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The assistant MUST offer four items: full song MIDI, track MIDI files, stem metadata (stems.json and the DAW import checklist), and audio previews (song and per-track WAV). Each item can be ticked independently.
- **FR-002**: Before writing, the assistant MUST show the full destination and every file it will write, marking files that already exist.
- **FR-003**: MIDI files and stem metadata MUST be produced by the existing production export, unchanged, and be byte-identical to it for the same song and name.
- **FR-004**: When any planned file exists, writing MUST require an explicit confirmation that lists those files and defaults to cancel. Cancelling MUST write nothing.
- **FR-005**: Only planned files may be created or replaced. Other files in the destination MUST NOT be touched or deleted.
- **FR-006**: Every file MUST be written atomically, so that a failure leaves either the old file or the new file, never a partial one. Any temporary staging data MUST be removed on every path (success, cancel, failure).
- **FR-007**: Audio previews MUST be rendered with the selected instrument source. They cover the whole song, and each non-empty track is rendered on its own.
- **FR-008**: Exporting MUST NOT change the song or its history.
- **FR-009**: The assistant MUST be keyboard operable and named, and the menu command MUST be in the keyboard reference.

### Key Entities

- **Export choice**: the four item flags, the destination folder and the name.
- **Plan**: the destination directory and its files, each with a relative path, a kind (song MIDI, track MIDI, stem metadata, audio preview) and whether it already exists.
- **Result**: the files written, the files replaced, and any audio failure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the same song and name, 100% of the assistant's MIDI and metadata files are byte-identical to the production export.
- **SC-002**: A declined overwrite leaves 100% of existing files byte-identical, and 0 new files are created.
- **SC-003**: Files outside the plan are never modified (0 changes).
- **SC-004**: The plan shown equals the set of files written (no surprises).

## Assumptions

- The assistant is one dialog, not a multi-page wizard, because the four choices are independent.
- Articulation maps and controller lanes stay at the production export defaults, as in File > Export production MIDI. Advanced production options remain in that export and the CLI.
- Audio previews are 44.1 kHz 16-bit stereo WAV files from the offline renderer. No real-speaker listening is claimed.
- The existing File > Export production MIDI command stays as it is; the assistant is an additional guided path. In the interface it is called "Guided export" (File > Guided export...), because the UX glossary (MG-308) reserves "assistant" for AI roles.
