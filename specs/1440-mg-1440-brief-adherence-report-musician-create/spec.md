# Feature Specification: Style profile from my own MIDI folder (MG-1440)

**Feature Branch**: `feat/g-brief-critique`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1440 brief adherence report, musician: create. AC-1: A musician can derive a style profile from their own MIDI folder after declaring that they own or may use the files; the profile sets generation defaults (tempo range, key, density, instrument programs) from simple statistics only, records the folder's file hashes and the declaration, and trains no model." Source CAP-0127 (R-IDEA-11917, R-IDEA-31221). Fail: a profile is derived without the ownership declaration, or the profile holds learned weights instead of statistics.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a documented default.

- Q: Is the profile path in the output a full path or just the file names? → A: File names only (no folder path), so the profile does not record where the musician keeps files.
- Q: What exact declaration text is recorded? → A: "The person declared that they own these files or may use them (not verified)."
- Q: Does an existing output file get overwritten? → A: Yes, like other `--out` options; the profile is written only after every file is read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Derive a style profile from my own files (Priority: P1)

A musician has a folder of their own MIDI songs. They declare that they own the files or may use them, and ask for a style profile. The system reads every MIDI file in the folder, computes simple statistics (tempo range, the most frequent key, the median note density, the most used instrument programs), and writes a profile file that records each file's name and hash, the declaration, and the statistics as generation defaults. No model is trained; the profile holds only those numbers.

**Independent Test**: A folder of three planted MIDI files (tempos 90, 100, 110; two in A minor, one in C major) gives a profile with tempo range 90-110, key A minor, three file hashes and the declaration; the same folder without the declaration is refused and no profile is written.

**Acceptance Scenarios**:

1. **Given** a folder with MIDI files and the declaration, **When** the musician runs `midigenesis style-profile --from DIR --declare-own-files --out PROFILE.json`, **Then** the profile lists every file with its hash, the declaration text, and the defaults: tempo minimum, maximum and median, key, median notes per bar, and up to 8 instrument programs by use.
2. **Given** the same folder without `--declare-own-files`, **When** it runs, **Then** it is refused (exit 2, naming the missing declaration) and no profile file is written.
3. **Given** a profile, **When** the musician runs `midigenesis generate --style-profile PROFILE.json --out song.mid` without `--tempo` or `--key`, **Then** the song uses the profile's median tempo and key, and the command prints which defaults came from the profile; an explicit `--tempo` or `--key` wins over the profile.

### Edge Cases

- A folder with no MIDI file (`.mid`/`.midi`, not recursive) is refused (exit 5); no profile is written.
- An unreadable or invalid MIDI file stops the run with its name (exit 3 or 4); nothing is written.
- More than 500 MIDI files are refused (exit 5).
- Files with no pitched notes count for tempo but not for key; when no file has pitched notes, the key default is absent.
- Drum tracks (channel 10) are not counted as instrument programs.
- A profile file that is not a style profile, or whose declaration is missing, is refused by `generate` (exit 5).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Deriving a profile MUST require the ownership declaration; without it nothing is read past the option check and nothing is written.
- **FR-002**: The profile MUST record the declaration text ("The person declared that they own these files or may use them (not verified)."), and every source file's name (no folder path) and SHA-256 hash, in file-name order.
- **FR-003**: The defaults MUST be simple statistics only: tempo minimum, maximum and median of the files' first tempos (BPM, rounded to whole numbers); the most frequent notes-only key (ties: the key met first in file-name order); the median of the files' notes per bar (2 decimals); the up to 8 most used non-drum GM programs by note count (ties: lower program first).
- **FR-004**: The profile MUST say how each default was computed and that no model is trained and no weights are stored; it MUST hold no other numeric data.
- **FR-005**: `generate --style-profile FILE` MUST use the profile's median tempo and key when `--tempo` / `--key` are not given, print one line naming the defaults taken from the profile, and otherwise generate as before. Density and programs are recorded in the profile but not yet applied by `generate`.
- **FR-006**: The command MUST be offline: it reads only the named folder and writes only the named output file.

### Key Entities

- **Style profile** (`midigenesis.style_profile/1`): declaration, sources (name, sha256), defaults (tempo_min, tempo_max, tempo, key, notes_per_bar, programs), method text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted folder the profile gives tempo 90-110 (median 100), key A minor and three hashes matching the files (AC-1).
- **SC-002**: Without the declaration the run is refused and no file exists afterwards (AC-1 fail condition).
- **SC-003**: The profile contains only the listed statistics and the method text stating no model is trained (AC-1 fail condition).
- **SC-004**: A song generated with the profile and no tempo option has the profile's median tempo.

## Assumptions

- The idea source marked personal profiles "HOLD until separate owner approval, after POP-06"; the lead assigned MG-1440 in this group, so it is built as specified here and the hold is reported to the lead.
- The declaration is a flag the musician gives; the system cannot verify ownership and says so in the profile.
- Applying density and instrument programs in generation is later work; this feature records them.
