# Feature Specification: SoundFont under a non-ASCII path loads and plays in preview

**Feature Branch**: `feat/g-audio-render`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1429 (CAP-0120 part 3, audio render: SoundFont loader; AC-2 restored from CAP-0124): a SoundFont stored under a folder whose
name has non-ASCII characters (for example `C:/Musik/Klänge/piano.sf2`) loads and plays in preview on Windows, Linux and macOS. When it still
cannot load, the musician is told that the path's characters are the cause, not a generic load failure, and a missing file is reported as missing.

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question needed).

- Q: When a narrow spelling is used, is the musician told? → A: Yes, in the backend reason only ("loaded through the short path"); the
  preview simply plays. The banner stays the normal FluidSynth one.
- Q: Can a corrupt file at a non-ASCII path be reported as an encoding failure? → A: No. `soundfont.path_encoding` is reported only for a file
  that exists and passed the SoundFont header and fingerprint checks; anything else keeps its existing code.
- Q: Does the encoding message show the full path? → A: It shows the file name and the first non-ASCII character found; the message stays local
  (status and log), never sent anywhere.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Preview with a SoundFont in a folder with accented letters (Priority: P1)

A musician in Germany keeps their SoundFonts in `C:/Musik/Klänge/`. They choose `piano.sf2` there as the preview instrument, approve it and press
play. The preview uses the SoundFont, exactly as it would from a plain folder.

**Why this priority**: musicians name folders in their own language; a preview that silently falls back to the built-in oscillator because of a
folder name is a broken feature for them.

**Independent Test**: resolve the audio backend for an approved SoundFont copied into a folder with non-ASCII characters, using a synthesizer
library that can only open paths spelled in the system's legacy narrow encoding, and check that the SoundFont backend is chosen and a render
loads that file.

**Acceptance Scenarios**:

1. **Given** an approved SoundFont at a path containing `Klänge` and a synthesizer library that accepts the path as given, **When** the preview
   backend is resolved, **Then** the SoundFont backend is used and the file is loaded under that path.
2. **Given** the same SoundFont and a synthesizer library that only understands the legacy narrow spelling of paths, **When** the preview backend is
   resolved on a system where a lossless narrow spelling of that same file exists, **Then** the SoundFont backend is used, the probe and the render
   load the same narrow spelling, and the preview plays.
3. **Given** the SoundFont backend was chosen through a narrow spelling, **When** a song is rendered for preview, **Then** the render loads the
   SoundFont through that spelling (not the one that failed).

---

### User Story 2 - Told why it failed (Priority: P2)

When no spelling of the path works, the musician sees that the characters in the path are the cause and what to do (move or rename the folder),
instead of "FluidSynth could not load the SoundFont".

**Why this priority**: a generic message sends the musician to re-download or re-approve a SoundFont that is fine.

**Independent Test**: resolve the backend for each fixture (non-ASCII path that cannot be spelled narrowly, missing file, ASCII path the library
refuses) and compare the reported code and message.

**Acceptance Scenarios**:

1. **Given** an approved, valid SoundFont at a non-ASCII path and no spelling that the library can open, **When** the backend is resolved, **Then**
   it falls back to the built-in oscillator with code `soundfont.path_encoding`, and the message names the file, the first non-ASCII character in
   the path as the cause, and suggests a folder with plain letters.
2. **Given** a SoundFont path under a non-ASCII folder that does not exist, **When** the backend is resolved, **Then** the code is
   `soundfont.missing`, and the message does not mention encoding.
3. **Given** an ASCII path to a valid, approved file that the library refuses, **When** the backend is resolved, **Then** the code stays
   `soundfont.load_failed` and the message does not mention encoding.

### Edge Cases

- The file is valid and the path is non-ASCII, but the library loads the path as given: no other spelling is tried; the given path is used.
- The legacy narrow encoding cannot represent a character (for example Japanese letters on a Western code page): that spelling is not used,
  because a lossy spelling could name a different file.
- Short (8.3) names are switched off on the volume: no short spelling exists; only the remaining spellings are tried.
- Linux and macOS: paths are bytes in UTF-8 there, so the path as given is the only spelling; a refusal on a non-ASCII path still reports
  `soundfont.path_encoding` only when the file exists and is a valid SoundFont.
- The musician chose the built-in oscillator: nothing is probed (unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview backend resolution MUST first try the SoundFont path as given (UTF-8) and use it when the synthesizer library loads it.
- **FR-002**: When the path as given is refused and the path contains a non-ASCII character (any character above code 127, anywhere in the
  path), the resolution MUST try the other spellings of the same
  file that are lossless on the platform, in this order: the Windows short (8.3) path when it exists and is pure ASCII, then the Windows legacy
  narrow code page spelling only when converting it back gives exactly the original path. No spelling is tried on Linux or macOS beyond the path as
  given.
- **FR-003**: The spelling that loaded in the probe MUST be the one handed to the renderer, so preview and render never load different spellings.
- **FR-004**: When every spelling is refused for an existing, valid, approved SoundFont at a non-ASCII path, the resolution MUST fall back to the
  built-in oscillator with code `soundfont.path_encoding` and a message that names the file and the first non-ASCII character of the path as the cause and suggests
  moving the file to a folder with plain letters; the code is used only when the file exists and passed the SoundFont header and fingerprint
  checks. The fallback is announced like every other fallback (never silent).
- **FR-005**: A missing SoundFont MUST be reported as `soundfont.missing` whatever the characters of its path; an ASCII path that the library
  refuses MUST keep `soundfont.load_failed`. Neither message mentions encoding.
- **FR-006**: The approval check, the fingerprint and the order of checks before the probe MUST stay unchanged; only approved files are probed.
- **FR-007**: Nothing is downloaded, no new library or asset is added, and the composition core stays free of the UI toolkit.
- **FR-008**: When a spelling other than the path as given is used, the backend reason MUST name it ("loaded through the short path" or
  "loaded through the system code page").

### Key Entities

- **Path spelling**: one way of naming the same SoundFont file to the synthesizer library (as given, short name, legacy narrow); has a label used
  in the diagnostic.
- **Load diagnostic**: the code (`fluidsynth.ok`, `soundfont.missing`, `soundfont.load_failed`, `soundfont.path_encoding`) and message reported
  by the backend resolution.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture with a narrow-only library and a lossless narrow spelling, 100% of resolutions choose the SoundFont backend and the
  renderer receives the spelling that loaded (test `qt.fluidsynth.non_ascii_soundfont_path`).
- **SC-002**: Across the three failure fixtures (encoding, missing, ASCII refusal), each reports its own code; the encoding message appears only in
  the encoding fixture (0 false encoding messages, 0 generic messages for the encoding case).
- **SC-003**: Existing SoundFont loader tests keep passing unchanged.

## Assumptions

- Modern synthesizer library builds open UTF-8 paths on every platform; the extra spellings exist for older Windows builds that open the path with
  the legacy narrow code page.
- Tests use the in-process synthesizer mock with a mode that refuses non-ASCII bytes; no real synthesizer, SoundFont download or audio device.
  "Plays in preview" is checked as the renderer loading the chosen spelling and producing sound from the mock.
- The Windows short-path and code-page spellings are checked on Windows only; the Linux and macOS behaviour is the path as given plus the
  diagnostic, checked by the same test on those platforms.
- Source files under the renderer (export) are owned by a sibling branch and are not changed; the work stays in the studio's audio service layer.
