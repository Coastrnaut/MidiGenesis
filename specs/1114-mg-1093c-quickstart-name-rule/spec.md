# Feature Specification: Quick-start folder names follow the shared device-name rule (MG-1093c)

**Feature Branch**: `round8/r8-small-fixes` (spec folder `specs/1114-mg-1093c-quickstart-name-rule`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1093c, allotted by the lead under cycle-time rule 7 (lead decision 2026-12-10, reversible): a follow-up of
MG-1093b (`specs/1113-mg-1093b-shared-file-name-rule`), which made one shared Windows device-name rule for the export
name rule and the archive import name rule. The quick-start flow (MG-448, `specs/448-mg-448-quick-start-flow`) still
keeps a third, older device-name list. It misses `COM0`, `LPT0`, `CONIN$` and `CONOUT$`, so the quick start can propose
or accept a song folder that Windows opens as a device. The quick start must use the shared rule. Predecessor: MG-1093b.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-default decision.

- Q: Does the wider rule apply to parent folders of the chosen location as well as to the song folder name? → A: Yes; every parent component is checked with the same shared rule, as the quick start already does for the older list (drive part excluded).
- Q: How is a proposed folder name repaired when the title is one of the newly covered device names? → A: The same way as today: " song" is added before the first period (or at the end), for example `COM0` becomes `COM0 song` and `CONIN$.mid` becomes `CONIN$ song.mid`.
- Q: Do the messages or diagnostic codes change? → A: No; the newly covered names are reported with the existing `composer.location.reserved` code and wording.
- Q: Does the rule differ between Windows, Linux and macOS? → A: No; as before, the quick start applies the Windows device-name rule on every platform so a song folder moves between platforms.
- Q: Are any other device-name lists in the product left after this change? → A: No; a search of the product sources finds only the quick-start list and the shared rule, so after this feature the shared rule is the only one (SC-004). Letter case is compared for ASCII letters only, as in the shared rule (the old list used the C-locale lower-casing, which gives the same result).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A proposed song folder is never a device name (Priority: P1)

A person starts a new song in the quick start and types a title such as `COM0`, `LPT0`, `CONIN$` or `CONOUT$.mid`. The
quick start proposes a folder name that Windows treats as an ordinary folder, and that proposal passes the location
check.

**Why this priority**: a folder named after a device cannot be created or is opened as a console or port, so the first
save of a new song fails or writes to the wrong place.

**Independent Test**: propose folder names for every device-name form the shared rule covers; each proposal is not a
device name and the location check accepts it under `C:\Music`.

**Acceptance Scenarios**:

1. **Given** the title `COM0`, **When** the quick start proposes a folder, **Then** it proposes `COM0 song`.
2. **Given** the title `lpt0`, **When** the quick start proposes a folder, **Then** it proposes `lpt0 song`.
3. **Given** the titles `CONIN$` and `CONOUT$.mid`, **When** the quick start proposes folders, **Then** it proposes
   `CONIN$ song` and `CONOUT$ song.mid`.
4. **Given** the titles `COM¹`, `CON`, `NUL.txt` and `Console`, **When** the quick start proposes folders, **Then** the
   results are unchanged from today: `COM¹ song`, `CON song`, `NUL song.txt` and `Console`.

---

### User Story 2 - A typed folder or location that is a device name is refused (Priority: P1)

A person edits the proposed folder name, or picks a location whose path passes through a folder named after a device.
The quick start refuses it with the existing "reserved for devices" problem before anything is written.

**Why this priority**: the location check is the last guard before the song folder is created.

**Independent Test**: check the folder names `COM0`, `LPT0`, `CONIN$`, `conout$ .txt` and the locations `C:\COM0\x`
and `C:\Music\CONIN$`; each is refused with `composer.location.reserved`.

**Acceptance Scenarios**:

1. **Given** the folder name `COM0`, `LPT0`, `CONIN$` or `conout$ .txt` under `C:\Music`, **When** the location is
   checked, **Then** the problem `composer.location.reserved` is reported.
2. **Given** the location `C:\COM0\x` or `C:\Music\CONIN$` with the folder `Song`, **When** the location is checked,
   **Then** the problem `composer.location.reserved` is reported.
3. **Given** the folder names `COM10`, `CONIN`, `CONOUT$x` and `Console`, **When** the location is checked, **Then** no
   reserved-name problem is reported.

### Edge Cases

- Trailing spaces before the extension (`CONIN$ .mid`) still count as the device name, as in the shared rule.
- Letter case is ignored for ASCII letters (`conin$`, `Com0`).
- `COM10`, `LPT10` and `COM` alone are not device names.
- A name with a superscript digit other than 1, 2 or 3 (`COM⁴`) is not a device name.
- The drive part of the location (`C:`) is never checked as a component.

## User-visible changes

| Input | Before | After |
|-------|--------|-------|
| Title `COM0` / `LPT0` | proposed folder `COM0` / `LPT0` | `COM0 song` / `LPT0 song` |
| Title `CONIN$` / `CONOUT$.mid` | proposed folder `CONIN$` / `CONOUT$.mid` | `CONIN$ song` / `CONOUT$ song.mid` |
| Folder name `COM0`, `LPT0`, `CONIN$`, `CONOUT$` (with or without an extension) | accepted | refused, `composer.location.reserved` |
| Location with a parent folder `COM0`, `LPT0`, `CONIN$` or `CONOUT$` | accepted | refused, `composer.location.reserved` |

Every other title, folder name and location gives the same result as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The quick start MUST decide whether a name is a device name with the single shared rule of MG-1093b, the
  same rule the export and archive import name rules use; it MUST keep no device-name list of its own.
- **FR-002**: A proposed song folder name MUST NOT be a device name under the shared rule; when the cleaned title is one,
  " song" MUST be added before its first period (or at its end), within the existing folder-name length limit.
- **FR-003**: The location check MUST report `composer.location.reserved` when the song folder name, or any parent folder
  of the location other than the drive part, is a device name under the shared rule.
- **FR-004**: Messages, diagnostic codes, the length limit and every other location rule MUST stay unchanged; titles and
  locations that are not device names under the shared rule MUST give the same result as before.
- **FR-005**: The quick-start checks MUST cover each newly covered form (`COM0`, `LPT0`, `CONIN$`, `CONOUT$`, with an
  extension, with a trailing space, in lower case) for both the folder proposal and the location check, and keep the
  existing cases passing.

### Key Entities

- **Proposed folder name**: the folder name the quick start derives from the song title.
- **Location check result**: the list of problems and warnings for a parent location plus folder name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the device-name forms covered by the shared rule are proposed as a song folder name (checked over at
  least 10 forms).
- **SC-002**: 100% of those forms typed as a folder name or used as a parent folder are refused with
  `composer.location.reserved`.
- **SC-003**: 100% of the quick-start cases that passed before still pass unchanged.
- **SC-004**: Exactly one device-name rule is used by the export, archive import and quick-start name checks.

## Assumptions

- The shared rule of MG-1093b is correct and complete; this feature only adopts it.
- The quick-start wizard (studio) calls the same proposal and location check, so it shows the new behaviour without
  changes of its own.
- No stored project or setting holds a quick-start folder proposal, so no migration is needed.
