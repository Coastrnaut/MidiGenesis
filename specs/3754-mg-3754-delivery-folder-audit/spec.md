# Feature Specification: Delivery-folder audit

**Feature Branch**: `feat/mg-3742-3764-export`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3754 (Music suggestion batch 3, owner decision 306; MS-24, P3, lesson L#8). Scope: "A command audits a
delivery folder: every expected file present, hashes match the manifest, no stray files, MIDI tracks and programs as
declared". Acceptance: AC-1 a planted complete folder passes. AC-2 a missing file, a changed hash and a stray file are
each reported by name.

## Background

Music delivers an album as a folder: the exact list of files, from the listed steps, with hashes (MS-24). Today a person
checks such a folder by hand. A single command should say whether the folder holds exactly what the manifest lists, and
whether each MIDI file has the tracks and programs the manifest declares. Planted fixtures only.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: What does the manifest look like? → A: a plain tab-separated text file, one file per line:
  `FILE<TAB>SHA256[<TAB>TRACKS[<TAB>PROGRAMS]]`. FILE is the path relative to the folder with `/` separators; SHA256
  is 64 lowercase hex digits; TRACKS (optional, MIDI only) is the track names in file order, separated by `;`;
  PROGRAMS (optional, needs TRACKS) is, for each of those tracks, its first program number 0..127 or `-` for none,
  separated by `;`. Empty lines and lines starting with `#` are ignored; a first line starting with `file<TAB>` is a
  header and ignored.
- Q: Which tracks count? → A: MIDI tracks that carry a track name, in file order (an unnamed tempo track is skipped).
- Q: What is a stray file? → A: any regular file under the folder, at any depth, that the manifest does not list. The
  manifest itself is not stray when it sits in the folder.
- Q: What is reported? → A: one line per finding, in a fixed order (missing, then sha_mismatch, tracks_mismatch,
  programs_mismatch in manifest order, then extra by path): `<kind> <file>[: detail]`, then a summary line
  `delivery-audit: files=N missing=a sha_mismatch=b extra=c tracks_mismatch=d programs_mismatch=e`. `--json` prints
  the same as one JSON object (schema `mg.delivery.audit/1`).
- Q: Exit codes? → A: 0 when nothing is found, 5 when anything is found, 2 for usage errors and a malformed manifest
  (the line number is named), 3 when the folder or manifest cannot be read. The audit never writes or changes a file.
- Q: Command name? → A: `midigenesis delivery-audit DIR --manifest FILE [--json]`.
- Q: How are paths compared? → A: as written, with `/` separators on every platform and case-sensitive; only regular
  files count (folders themselves are not findings).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A complete folder passes (Priority: P1)

**Independent Test**: a planted folder with two MIDI files and a text file, and a manifest that lists all three.

**Acceptance Scenarios**:

1. **Given** the planted complete folder, **When** it is audited, **Then** the exit code is 0 and the summary counts
   0 for every finding kind (AC-1).
2. **Given** the same manifest with TRACKS and PROGRAMS for the MIDI files, **When** audited, **Then** it passes.

### User Story 2 - Each problem is named (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the folder with one listed file removed, one file changed and one unlisted file added, **When** audited,
   **Then** the exit code is 5 and the output names `missing <file>`, `sha_mismatch <file>` and `extra <file>` (AC-2).
2. **Given** a MIDI file whose track names or programs differ from the manifest, **When** audited, **Then**
   `tracks_mismatch` or `programs_mismatch` names that file with the expected and found values.

### Edge Cases

- A manifest line with a bad hash, a missing tab or a program out of range: usage error naming the line.
- A listed file that is not a readable MIDI file but has TRACKS: `tracks_mismatch` with "not a MIDI file".
- A file listed twice: usage error naming the second line.
- A path that leaves the folder (`..`, absolute): usage error.
- Holdout paths are refused like the other commands (exit 7).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command MUST report every listed file that is not present as `missing`.
- **FR-002**: The command MUST report every present listed file whose SHA-256 differs as `sha_mismatch`.
- **FR-003**: The command MUST report every unlisted regular file under the folder as `extra`.
- **FR-004**: For listed MIDI files with TRACKS (and PROGRAMS), the command MUST compare them and report differences.
- **FR-005**: Output order, format and exit codes MUST be as in Clarifications; the same input gives the same output.
- **FR-006**: The command MUST NOT write, move or change any file.

### Key Entities

- **Manifest line**: file, sha256, optional track names, optional programs.
- **Finding**: kind, file, detail.

## Success Criteria *(mandatory)*

- **SC-001**: The planted complete folder passes with exit 0 (AC-1).
- **SC-002**: The planted broken folder gives exit 5 and names the missing, changed and stray file (AC-2).
- **SC-003**: A track or program difference is named for its file.
- **SC-004**: Two runs give byte-identical output.

## Assumptions

- Test name: `cli.delivery_audit`; planted folders are written by the test from charts and text it creates.
- The factory's own delivery step is unchanged; this is a separate read-only check.
