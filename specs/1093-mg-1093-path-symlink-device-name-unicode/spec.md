# Feature Specification: Path, link, device-name and Unicode tests

**Feature Branch**: `round8/mg-1062-1093-faults` (group G21; spec folder
`specs/1093-mg-1093-path-symlink-device-name-unicode`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1093 (Round 8, handle F40-B, group G21, wave 4). Plan entry "MG-1093 — F40-B" in
`docs/lab/engineering/rounds/round8/round8-plan.md` ("path, symlink, device names, Unicode cut; shared name rule
requested from F08"); master plan §6 R8F40-AC04 ("Symlink/traversal and Unicode names; Import/export. Expect Allowed
root respected. Negative: No parent scan."). Files: `tests/reliability/paths/` (new), cases added to MG-1092's
reliability test family, and MG-1092's fault map row F40-17 turned from `gap` to `covered`. Predecessor MG-1092. No
product change: a defect found is recorded as a finding for F08 (the owner of file I/O and names), together with the
request for one shared name rule.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: How does CTest show a case whose link rows could not run for lack of privilege? → A: As skipped ("Not Run"), never
  passed and never failed: the case exits with a dedicated skip code that the test registers as its skip return code,
  after printing `SKIPPED: <reason>`; the evidence file lists skipped cases separately.
- Q: Where exactly do the allowed-root files live? → A: Under the case's temporary folder: `<tmp>/root/` is the allowed
  root, `<tmp>/above.mgl` is the parent-folder project, `<tmp>/outside/` holds the link targets; nothing is created
  outside `<tmp>`.
- Q: Which product writer, reader and listing does the Unicode round trip use? → A: The shared atomic writer and bounded
  reader for every name, the project save and load for two of them, and the MCP project listing for the `.mgl` names
  (the product listing a connected assistant sees); a plain folder listing is used only to report what the file system
  stored.
- Q: Which device-name rows are "documented" for each rule? → A: CON, PRN, AUX, NUL, COM1-9, LPT1-9 in any letter case,
  bare or with an extension, for both rules; for the import rule also any component ending in a dot or a space (its
  documented rule). Every other row (CONIN$, CONOUT$, superscript digits, `COM0`, `LPT0`, names with a trailing space
  and extension for the export rule) is undocumented and reported as a finding.
- Q: Are the mixed-separator containment rows run on Linux and macOS? → A: No: backslash is an ordinary name character
  there, so those rows are Windows-only and marked as such; every other row runs on every platform.

## User Scenarios & Testing *(mandatory)*

The users are a person who imports and exports songs with any file name their system allows, and the reviewer who has
to see that no name, link or path can make the product read or write outside the folder it was given.

### User Story 1 - A path cannot climb out of the folder it is checked against (Priority: P1)

The product's shared folder-containment rule says whether a path lies inside a folder. Traversal forms (`a/../x`,
`a/b/../../x`, mixed `/` and `\` separators on Windows, trailing separators, letter-case differences) are judged
correctly under both the exact and the case-insensitive rule, and a symbolic link inside the folder that points outside
it counts as outside (R8F40-AC04 "traversal").

**Why this priority**: every export and import guard in the product calls this one rule.

**Independent Test**: one case with a hand-written table of (path, folder, rule, expected inside/outside) rows over real
folders in the case's temporary folder; one case with real links (inside-to-outside link, a chain of two links, a
dangling link).

**Acceptance Scenarios**:

1. **Given** a folder `root` and the path `root/a/../../outside/x`, **When** containment is checked, **Then** the answer
   is outside; `root/a/../x` is inside.
2. **Given** a link `root/escape` pointing to a folder outside `root`, **When** `root/escape/song.mid` is checked,
   **Then** it is outside; a link pointing to a folder inside `root` stays inside.
3. **Given** link creation is not permitted for this user, **When** the link case runs, **Then** it reports skipped with
   the reason and does not pass.

---

### User Story 2 - Listing projects never leaves the allowed root (Priority: P1)

The MCP workspace project listing is given one root folder. The root holds an ordinary project, a link to a folder
outside the root that holds a project, a link to a project file outside the root, and a project in a parent folder of
the root. Only the ordinary project is listed; links are never followed; nothing above the root is listed (R8F40-AC04
"allowed root respected", negative "no parent scan").

**Why this priority**: an assistant connected over MCP must see only the folders the person chose.

**Independent Test**: build the folder tree in the case's temporary folder, list projects, compare the listed file set
with the expected set.

**Acceptance Scenarios**:

1. **Given** the tree above, **When** projects are listed, **Then** exactly the in-root project is listed.
2. **Given** a root given as a relative path, a network (UNC) path, a whole drive or a missing folder, **When** the
   listing is created, **Then** it is refused with `mcp.workspace.bad_root` (the network form before any access); an
   absolute root spelled with `..` components lists the same projects as its plain spelling.

---

### User Story 3 - Device names are handled by one documented rule (Priority: P2)

One shared table of Windows device names (CON, PRN, AUX, NUL, COM1-9, LPT1-9; with extensions, trailing dots and
spaces, mixed case; CONIN$, CONOUT$; COM and LPT with superscript digits 1-3) is run through the export file-name rule
and the archive import name rule. Each rule is checked against its own documented behaviour; a name one rule makes safe
and the other refuses, or a name neither rule documents, is listed as a finding for F08 with the request for one shared
rule (the plan's "shared name rule requested from F08").

**Why this priority**: a device name as a file name opens a device instead of a file on Windows.

**Independent Test**: one case; every documented row must hold (fails otherwise); undocumented rows are printed as
findings and counted, never silently passed.

**Acceptance Scenarios**:

1. **Given** `con.mid`, **When** the export rule makes a name, **Then** the result is not a device name; **When** the
   import rule checks `con.mid`, **Then** it is refused with `ws.archive.path`.
2. **Given** `CONIN$` or `COM¹`, **When** both rules run, **Then** the outcome is printed as a finding line
   `FINDING <rule> <name> <outcome>` whatever it is.

---

### User Story 4 - Unicode names survive save, list and read (Priority: P2)

Files named in NFC and NFD forms, CJK, Cyrillic, emoji (4-byte UTF-8), with a right-to-left mark and with a combining
sequence are saved through the product writer, found again by a folder listing and read back byte for byte. The export
name rule's 100-byte cut is checked on long names made of multi-byte characters: a cut that splits a UTF-8 sequence is
recorded as a finding (R8F40-AC04 "Unicode names", the plan's "Unicode cut").

**Why this priority**: songs are named in every script; a broken name loses the file for the person.

**Independent Test**: one case for round trips (all names must round-trip), one case for the cut (prints the cut
outcome of each long name; a split sequence is a finding, not a silent pass).

**Acceptance Scenarios**:

1. **Given** each Unicode name, **When** a song is saved and the folder is listed, **Then** the listed name equals the
   saved name byte for byte and the content reads back unchanged.
2. **Given** a 150-byte name made of 3-byte characters, **When** the export rule shortens it, **Then** the result is
   valid UTF-8 or a finding is recorded naming the input and the cut position.

### Edge Cases

- NFC and NFD forms of the same visible name are different byte strings; on file systems that normalize names (macOS
  APFS does not normalize; HFS+ does) both may map to one file: the case records which happened and only requires that
  each saved name can be read back by the name it was saved under.
- A link that cannot be created (no privilege, Developer Mode off) makes only the link rows skipped; the other rows of
  the same case still run, and the case never prints OK while a row is skipped.
- Junctions (Windows directory junctions) need no privilege but have no standard library constructor; they are out of
  scope here and listed in the fault map as a gap with that reason.
- Names that are invalid on the file system (a trailing dot on Windows) are never created; they are only passed to the
  name rules.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A containment case MUST check a hand-written table of at least 20 (path, folder, rule, expected) rows
  through the shared containment rule, including `..` forms, mixed separators (Windows-only rows), trailing separators and
  letter-case differences under both rules; every row MUST match.
- **FR-002**: A link case MUST create, inside its temporary folder only, a link to a folder outside the checked folder,
  a link to a folder inside it, a chain of two links and a dangling link, and MUST check containment of paths through
  each (outside, inside, outside; for the dangling link: no crash, a write through it fails and creates nothing, and an
  "inside" answer is printed as a finding for F08 because the write would land outside once the target exists).
- **FR-003**: When a link cannot be created, the affected rows MUST be reported `SKIPPED: <reason>`, the case MUST not
  print OK and MUST end with the skip code registered as the test's skip return code (CTest shows it not run); no privilege, registry or machine-wide setting is changed to make it possible.
- **FR-004**: An allowed-root case MUST list projects through the MCP workspace listing over a root holding one ordinary
  project, a folder link and a file link to projects outside the root, with a project in the root's parent folder; the
  listed set MUST be exactly the ordinary project. Without link privilege the link entries are skipped as in FR-003 and
  the parent-folder check still runs.
- **FR-005**: A device-name case MUST run one shared table through the export name rule and the archive import name
  rule; documented names (CON, PRN, AUX, NUL, COM1-9, LPT1-9, with and without extension, any letter case) MUST come
  out safe from the export rule and refused by the import rule; every other table row MUST be printed as
  `FINDING <rule> <name> <outcome>` and counted.
- **FR-006**: A Unicode case MUST save a song under each name of a table of at least 8 Unicode names through the shared
  atomic writer (two of them also through the project save and load), find each `.mgl` name in the MCP project listing
  and every name in a folder listing, and read each back byte for byte.
- **FR-007**: A Unicode-cut case MUST pass long names of 2-, 3- and 4-byte characters through the export name rule and
  check that each result is valid UTF-8 and at most 100 bytes; a split sequence MUST be printed as a finding naming the
  input and recorded in the feature's evidence for F08; the case fails only on an over-long result or a crash.
- **FR-008**: All cases MUST create files and links only inside their own temporary folder under the build tree, remove
  them on success, use ASCII test names `core.r8_reliability_paths_<case>`, and link only the product's Qt-free
  libraries and the test harness.
- **FR-009**: MG-1092's fault map row F40-17 MUST name these tests and become `covered`; R8F40-AC04 joins the required
  ids of the map check; a junction row is added as a `gap` with its reason.
- **FR-010**: Findings MUST be listed in `specs/1093-mg-1093-path-symlink-device-name-unicode/evidence/findings.md` with the request to F08 for one shared name rule; no
  product source is changed by this feature.

### Key Entities

- **Containment row**: path, folder, rule (exact | case-insensitive), expected (inside | outside).
- **Device-name row**: name, documented (yes | no), expected export outcome, expected import outcome.
- **Finding**: rule, input, outcome, why it matters; destined for F08.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of at least 20 containment rows match their expected answer.
- **SC-002**: With link privilege, 4 of 4 link rows behave as stated; without it, the link case reports skipped (0 false
  passes).
- **SC-003**: The project listing returns exactly 1 project of the 4 planted (or exactly 1 of 2 without links).
- **SC-004**: 100% of documented device-name rows hold for both rules; every undocumented row appears as a finding line.
- **SC-005**: 100% of at least 8 Unicode names round-trip; every long-name cut result is at most 100 bytes, and each
  split sequence is reported as a finding.

## Assumptions

- The export name rule (`safeFileName`) documents: no separators, reserved names or traversal; the import name rule
  documents the device names CON, PRN, AUX, NUL, COM1-9, LPT1-9 "also with an extension". Names beyond those (CONIN$,
  CONOUT$, superscript digits) are undocumented for both and are findings by definition.
- Link creation uses the standard library; Windows needs the create-symbolic-link privilege or Developer Mode, which
  this feature never turns on.
- The macOS/Linux runs of the same cases are informative (Windows is the platform of record).
