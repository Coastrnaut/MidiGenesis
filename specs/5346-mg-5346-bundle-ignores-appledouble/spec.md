# Feature Specification: A bundle export isn't stopped by a Mac's hidden files beside its own files

**Feature Branch**: `feat/g18-small-faults-2` (ledger id MG-5346, spec folder `specs/5346-mg-5346-bundle-ignores-appledouble`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5346; `closeout/overwrites-g17.md` proposal 3. It extends the rule of MG-4876.

## Background (facts at 21355ace47)

A song bundle is a folder with the files that an export wrote and a `manifest.json` that lists them. A replacing export removes the whole old
folder, so MG-4876 refuses it when the folder also holds something that the export didn't make. A few files that the system makes don't count:
`.DS_Store`, `Thumbs.db` and `desktop.ini`.

On a stick or a network folder without Mac file rights, macOS keeps a file's extra data in a hidden file beside it: `._NAME` beside `NAME`. Such
a bundle therefore counts as one with foreign files, and every replacing export of it is refused, though the person put nothing there.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Which hidden files don't count? → A: `._NAME` in the same folder as `NAME`, where `NAME` is `manifest.json` or a file that the manifest
  lists. Nothing else (order of the lead: only names that belong to a file of the bundle's own list).
- Q: Can a file of the person have such a name? → A: Hardly, but it could. So the file must also begin with the mark that macOS writes at the
  start of these files (the four bytes 00 05 16 07). Without the mark, or when it can't be read, it counts as the person's file.
- Q: What about `._tracks` beside the folder `tracks`, or `._.DS_Store`? → A: They count as foreign, as today: they don't belong to a file of the
  list. The export is refused and names them; nothing is lost.
- Q: The bundle's own file is gone and only its `._` file is left? → A: It doesn't count; its name still belongs to the list.
- Q: What happens to the hidden files at a replace? → A: They go with the old bundle, as the files they belong to.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A bundle on a Mac's stick can be exported again (Priority: P1)

**Why this priority**: today it is refused every time.

**Independent Test**: a bundle with a hidden Mac file beside each of its files is replaced.

**Acceptance Scenarios**:

1. **Given** a bundle with a hidden Mac file beside each of its files, **When** the song is exported again with the replace choice, **Then** the
   new bundle is in place, holds only its own files, and no old folder is left.

### User Story 2 - Nothing foreign is deleted (Priority: P1)

**Why this priority**: the old folder is removed as a whole, so a wrong guess would lose a person's work.

**Independent Test**: a bundle with a `._` file that doesn't belong to its list, and one whose `._` file isn't a Mac's.

**Acceptance Scenarios**:

1. **Given** a `._mine.txt` or `tracks/._take.mid` with no such file in the list, or a `._tracks` beside the folder, **When** the export is asked to
   replace, **Then** it is refused, names them and changes nothing.
2. **Given** a `._manifest.json` that holds the person's own text, or a folder of that name, **When** the export is asked to replace, **Then** it is
   refused in the same way.

### Edge Cases

- The hidden file appears after the export's first check, or after the exchange of the folders: the same rule is asked again there (MG-4876).
- A link with such a name counts as foreign.
- A folder that only looks like a bundle (no manifest) is never replaced, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A regular file `._NAME` with the Mac's mark at its start, in the folder of `NAME`, MUST NOT count as foreign when `NAME` is
  `manifest.json` or a file in the manifest's list.
- **FR-002**: Every other entry that begins with `._` MUST count as foreign, and a bundle with one MUST NOT be replaced or removed.
- **FR-003**: The rule MUST hold at every place that asks for foreign files in a bundle: the command line, `studio export`, the studio's window, and
  the checks before and after the folders are exchanged.
- **FR-004**: The refusal's code and words MUST stay as they are.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A bundle with a hidden Mac file beside each of its files is replaced in 1 of 1 tries (before: 0).
- **SC-002**: 0 foreign files deleted in 5 of 5 cases: no such file in the list, at the top and in a folder; beside a folder; the person's own
  text; a folder of that name.

## Assumptions

- The mark is the one of the AppleDouble format (RFC 1740).
- The album export has a rule of its own (MG-4915) and isn't part of this feature.
- Nothing is sent or asked; there is no privacy effect.
