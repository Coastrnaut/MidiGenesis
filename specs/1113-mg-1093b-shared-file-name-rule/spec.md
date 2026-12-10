# Feature Specification: One shared file-name rule for export and import (MG-1093 follow-up)

**Feature Branch**: `round8/mg-1079b-followups` (spec folder `specs/1113-mg-1093b-shared-file-name-rule`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1093b, allotted by the lead under cycle-time rule 7 (lead decision 2026-12-10, reversible): a follow-up of
MG-1093 (`specs/1093-mg-1093-path-symlink-device-name-unicode`, findings 1-5 in its `evidence/findings.md`). The export
name rule (the name MidiGenesis gives a song, stem, clip or package file it writes) and the archive import name rule (the
check every entry name of a portable project archive must pass) disagree: the export rule makes names the import rule
refuses, so an exported file cannot always be imported again. The export rule also cuts long names in the middle of a
multi-byte character, both rules accept console device names, and the folder-containment check judges a path through a
dangling folder link as inside the folder. Predecessor: MG-1093.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-default decision.

- Q: Should a path through a dangling link whose missing target would lie inside the folder be judged inside or outside? → A: Outside, whatever the link points to (the check does not guess where a missing target will be; conservative security choice).
- Q: How should the export rule treat bytes that are not valid UTF-8? → A: Each such byte becomes `_`, and the existing rule that collapses repeated `_` then applies, so a run of invalid bytes becomes one `_`.
- Q: Should the campaign and staged-campaign id rule ("the export rule leaves the id unchanged") follow the wider device-name set? → A: Yes; it is listed as a user-visible change (ids such as `COM0` or `CONIN$` are refused as ids).
- Q: Should the import rule refuse the new device forms in every path component or only the last? → A: In every component, as it already does for the other device names.
- Q: Does the containment change apply to the case-insensitive comparison mode too? → A: Yes; the dangling-link rule is independent of the letter-case rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An exported file name always imports again (Priority: P1)

A person exports a song whose title is a Windows device name in any of its forms (for example `COM¹`, `LPT0`,
`CON .mid`, `CONIN$`), or a long title in Japanese, Greek or emoji, and later puts the exported file into a portable
project archive and imports it. The import accepts every name the export rule produced, and the export never writes a
name Windows would open as a device.

**Why this priority**: an export that cannot be re-imported loses work silently at the worst moment (moving a project
to another machine); a device name can make a write go to a console or port instead of a file.

**Independent Test**: pass every documented device-name form and every finding input of MG-1093 through the export rule,
then pass each result through the import rule: every result is accepted, and none is a device name.

**Acceptance Scenarios**:

1. **Given** the title `COM¹`, **When** it is exported, **Then** the file name is `_COM¹` and the import rule accepts it.
2. **Given** the title `CON .mid` (a space before the extension), **When** it is exported, **Then** the name is
   `_CON .mid` and the import rule accepts it.
3. **Given** the titles `COM0`, `LPT0.mid`, `CONIN$`, `CONOUT$` and `conin$.mid`, **When** they are exported, **Then**
   each gets the `_` prefix and imports again.
4. **Given** an archive entry named `CONIN$`, `CONOUT$.mid`, `COM0` or `nul .txt`, **When** the archive is imported,
   **Then** it is refused with `ws.archive.path` ("uses a reserved device name") and nothing is written.

---

### User Story 2 - Long names are cut at a whole character (Priority: P1)

A person exports a song whose title is longer than the 100-byte limit and is written in a script whose characters take
2, 3 or 4 bytes. The exported name is at most 100 bytes, is valid UTF-8 and ends at a whole character.

**Why this priority**: a cut in the middle of a character gives a name that the import refuses ("not valid UTF-8") and
that other programs show as garbage.

**Independent Test**: export the 7 long names of MG-1093's `paths_unicode_cut` case: every result is valid UTF-8, at
most 100 bytes and imports again.

**Acceptance Scenarios**:

1. **Given** `a` followed by 60 two-byte characters (121 bytes), **When** it is exported, **Then** the name is `a`
   followed by 49 two-byte characters (99 bytes).
2. **Given** 40 four-byte emoji after 3 ASCII letters, **When** it is exported, **Then** the name is 99 bytes (3 + 24 x 4)
   and valid UTF-8.
3. **Given** a long name whose cut point leaves a trailing dot or space, **When** it is exported, **Then** that trailing
   dot or space is removed as well, so the import does not refuse it.

---

### User Story 3 - A path through a dangling folder link is outside (Priority: P2)

A command that writes into an allowed folder (album export, studio export) is given a path whose folder part is a link
inside the allowed folder that points to a folder that does not exist yet. The containment check answers "outside", so
the command refuses the path instead of relying on the write to fail.

**Why this priority**: today the write fails and creates nothing (MG-1093 checked it), but once the link target exists
the same path would write outside the allowed folder.

**Independent Test**: MG-1093's `paths_links` case with a link `dead -> ../missing`: the check answers outside; the
other link rows (outside, inside, chain) keep their answers.

**Acceptance Scenarios**:

1. **Given** `root/dead -> ../missing` (target missing), **When** `root/dead/x.mid` is checked against `root`, **Then**
   the answer is outside.
2. **Given** `root/inner -> root/real` (target exists inside), **When** `root/inner/x.mid` is checked, **Then** the
   answer stays inside.

### Edge Cases

- A name that is empty after cleaning stays `untitled` (unchanged).
- A device name followed by several spaces and then an extension (`aux   .mid`) is a device name for both rules.
- Letter case: `Conin$`, `cOm¹` are device names (ASCII letters are compared without case; the superscript digits are
  exact).
- `CLOCK$` stays an ordinary name for both rules (not a device on current Windows; MG-1093 informational row).
- A title with a byte sequence that is not valid UTF-8: each invalid byte becomes `_` on export (a run of them collapses to one `_`), so the result imports.
- A title with the DEL character (0x7F): it becomes `_` on export (the import refuses control characters).
- A cut that lands exactly after a whole character keeps all 100 bytes.
- A dangling link whose missing target would be inside the folder is also judged outside (the check does not guess
  where a missing target will be).
- A chain of links that ends in a missing target is judged outside.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One device-name rule MUST be shared by the export name rule and the archive import name rule. A name
  component is a device name when its part before the first `.`, with trailing spaces removed and ASCII letters compared
  without case, is one of: `CON`, `PRN`, `AUX`, `NUL`, `COM0`-`COM9`, `LPT0`-`LPT9`, `COM¹`, `COM²`, `COM³`, `LPT¹`,
  `LPT²`, `LPT³`, `CONIN$`, `CONOUT$`.
- **FR-002**: The export name rule MUST prefix `_` to a name that is a device name under FR-001 (today it does so only
  for `CON`, `PRN`, `AUX`, `NUL`, `COM1`-`COM9`, `LPT1`-`LPT9` without trailing spaces).
- **FR-003**: The archive import name rule MUST refuse an entry name with a component that is a device name under FR-001
  with `ws.archive.path` and the message "uses a reserved device name" (adds `CONIN$` and `CONOUT$`; the other forms are
  refused already).
- **FR-004**: The export name rule MUST cut a name longer than 100 bytes at the last whole UTF-8 character that fits in
  100 bytes, then remove trailing `_`, `.` and space characters again, then apply FR-002.
- **FR-005**: The export name rule MUST replace each byte that is not part of a valid UTF-8 character, and the DEL
  character (0x7F), with `_`, as it already does for control characters below 0x20.
- **FR-006**: For every input, the export rule's result MUST be accepted by the import rule (with the default 240-byte
  name limit). Tests MUST prove this for every documented device name in three letter cases, every MG-1093 finding input,
  the 7 long names of `paths_unicode_cut`, and the edge cases above.
- **FR-007**: The folder-containment check MUST answer outside for a target path any of whose existing components below
  the folder is a link whose target (followed through any chain) does not exist, whatever the link points to and in both
  letter-case modes. A chain longer than 40 links is also judged outside.
- **FR-008**: The containment answers for paths without a dangling link MUST stay as they are (MG-1093's 27 containment
  rows and its outside, inside and chain link rows).
- **FR-009**: Names without any of the forms above MUST be exported byte for byte as today, so existing exports, golden
  fixtures and campaign ids keep their names.
- **FR-010**: MG-1093's reliability cases MUST then report 0 findings for the shared rule, the cut and the dangling link,
  and their FINDING checks become plain expectations.

### User-visible changes

| Input | Before | After |
|-------|--------|-------|
| Export of `COM¹`, `LPT².mid`, `com³` | `COM¹`, `LPT².mid`, `com³` (import refused them) | `_COM¹`, `_LPT².mid`, `_com³` |
| Export of `COM0`, `LPT0.mid` | unchanged (import refused them) | `_COM0`, `_LPT0.mid` |
| Export of `CON .mid`, `nul .txt` | unchanged (import refused them) | `_CON .mid`, `_nul .txt` |
| Export of `CONIN$`, `CONOUT$`, `conin$.mid` | unchanged (a console device on Windows) | `_CONIN$`, `_CONOUT$`, `_conin$.mid` |
| Import of an entry named `CONIN$` or `CONOUT$` (any case, with or without extension) | accepted | refused, `ws.archive.path` |
| Export of a long multi-byte name | cut at 100 bytes, possibly mid-character | cut at the last whole character (at most 100 bytes) |
| Export of a name with DEL or invalid UTF-8 bytes | kept (import refused it) | each such byte becomes `_` |
| A studio or album export path through a dangling folder link | judged inside (the write then failed) | judged outside, refused before writing |
| A campaign or staged-campaign id equal to one of the new device forms (for example `COM0`) | accepted as an id | refused as an id (the id rule is "the export rule leaves it unchanged") |

### Key Entities

- **Device-name rule**: the set of FR-001 and the comparison (part before the first `.`, trailing spaces removed, ASCII
  case ignored).
- **Export name**: the result of the export name rule; valid UTF-8, no device name, at most 100 bytes before the `_`
  prefix that FR-002 adds to a device name (so at most 101 bytes, as today).
- **Archive entry name**: a `/`-separated name checked by the import rule (unchanged limits: 240 bytes, UTF-8, no
  control or reserved characters, no empty, `.` or `..` component, no component ending in a dot or space).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of export results for the FR-006 input set (at least 150 names) are accepted by the import rule.
- **SC-002**: 0 export results for that set are device names under FR-001.
- **SC-003**: 7 of 7 long names of `paths_unicode_cut` give valid UTF-8 of at most 100 bytes.
- **SC-004**: MG-1093's reliability path cases report 0 findings for findings 1-4 (the informational rows stay as notes).
- **SC-005**: Names outside the changed forms are unchanged: the existing export tests and golden checks that run on
  export names pass without an expected-value change.

## Assumptions

- The superscript digits are the UTF-8 forms C2 B9, C2 B2, C2 B3, as the import rule already reads them; other
  superscripts are not device names.
- `CLOCK$` is not a device on current Windows (MG-1093 informational row) and stays allowed.
- The 100-byte export limit and the 240-byte import limit stay.
- Links are judged with the file system's own link reading; no test needs more than ordinary user rights (a case that
  cannot create a link reports Not Run, as in MG-1093).
- The shared rule is Qt-free and lives with the core library, so both the export code and the workspace import use it.
