# Feature Specification: MusicXML schema validation with libxml2

**Feature Branch**: `feat/mg-860-musicxml-libxml2`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-860 (R6-285) MusicXML schema validation with libxml2. Why: theme T34 (Portable C++
tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the
MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: MusicXML exports are validated by a portable
validator. Acceptance: with libxml2 present, every MusicXML export that MSXML accepted is accepted and a planted invalid
file is rejected with the element named; with libxml2 absent the tests report skipped with the reason; tests named here
pass. Failure that must be detectable: a valid export is rejected, an invalid one accepted, or a missing libxml2 shows
as a pass."

## Context

MusicXML exports (from the `midigenesis export` CLI command and the `export.musicxml` MCP tool) are checked in CTest
against the vendored, unmodified official MusicXML 4.0 schema (`tests/fixtures/musicxml/xsd-4.0`). Today the check runs
a Windows-only PowerShell script that uses MSXML 6 (and, for a second test, .NET). The owner's portable-tooling rule
(2026-12-04) asks for repository checks in standard C++ with CMake and CTest only. This feature replaces the PowerShell
validator with a small portable validator program built on libxml2 (a development dependency, never shipped and never
downloaded by the build). When libxml2 is not installed the schema tests are reported **skipped with a stated reason**,
never passed.

| Old | New | CTest names |
|---|---|---|
| PowerShell validator, MSXML 6 engine | portable validator program (libxml2) | `export.musicxml_xsd`, `mcp.export_musicxml_xsd` (unchanged) |
| PowerShell validator, .NET engine | retired (one libxml2 engine is the independent replacement of MSXML; the retirement is recorded in the parity record) | `export.musicxml_xsd_dotnet` removed |
| none | guard that a missing libxml2 is a skip with a reason, never a pass | `governance.r6_musicxml_xsd_skip_reason` (new) |

## Clarifications

### Session 2026-12-05

- Q: Is libxml2 shipped? → A: No: it is a test-time dependency only.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Valid exports stay accepted, invalid ones are rejected with the element named (Priority: P1)

A developer, agent or the batch gate runs the Release test suite on a machine where libxml2 is installed. The two
schema tests export MusicXML (four presets plus the tempo/key-change fixture through the CLI; at least four documents
through the MCP export tool) and validate every document with the portable validator. All of them are accepted; a
planted invalid document is rejected and the rejection names the offending element.

**Why this priority**: this is the check itself; a validator that rejects good exports or accepts bad ones is worse
than none.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(export\.musicxml_xsd|mcp\.export_musicxml_xsd)$"` on a host
with libxml2 passes, and the validator run directly on the planted file exits non-zero with the element name.

**Acceptance Scenarios**:

1. **Given** libxml2 is installed and the build has the validator, **When** `export.musicxml_xsd` runs, **Then** every
   exported MusicXML document is reported `VALID`, the planted invalid document is reported `INVALID` with the element
   name `not-a-musicxml-element` in its line, and the test passes with `musicxml_xsd: OK`.
2. **Given** the same host, **When** `mcp.export_musicxml_xsd` runs, **Then** every MCP-exported document (at least 4)
   is `VALID`, the planted invalid document is `INVALID` with the element named, and the test passes with
   `mcp_musicxml_xsd: OK`.
3. **Given** the committed planted invalid fixture, **When** the validator checks it, **Then** it exits with the
   "invalid" exit code and names `not-a-musicxml-element`; it never exits 0.
4. **Given** a well-formed document that the schema rejects only because of a wrong root (`<score-timewise-x>`) or a
   malformed (not well-formed) document, **When** the validator checks it, **Then** it reports `INVALID` with a line
   number and exits non-zero (negative cases).
5. **Given** a document or schema that refers to a remote location (`http://...`), **When** the validator runs,
   **Then** no network connection is opened: the two schema imports resolve to the vendored local files and any other
   external reference is refused (reported, not fetched).

### User Story 2 - A missing libxml2 is a visible skip, never a pass (Priority: P1)

A developer or CI host without libxml2 configures and runs the suite. The two schema tests are reported **skipped**
by CTest, the output names the reason (libxml2 not found at configure time), and they never count as passed.

**Why this priority**: a silent pass on hosts without the library would hide that nothing was validated, which is
the failure the owner named.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_musicxml_xsd_skip_reason$"` passes;
on a host without libxml2, `ctest -R musicxml_xsd` lists the two schema tests as `Skipped`.

**Acceptance Scenarios**:

1. **Given** libxml2 is not found at configure time, **When** `export.musicxml_xsd` or `mcp.export_musicxml_xsd` runs,
   **Then** CTest reports it `Not Run (Skipped)`, the output contains `SKIPPED:` and the reason, and it does not
   contain the `OK` pass line.
2. **Given** either schema test driver is run with a forced skip reason, **When** the guard
   `governance.r6_musicxml_xsd_skip_reason` runs it, **Then** the driver exits with the skip code (not 0), prints the
   reason and no pass line; a driver that exits 0 or prints the pass line on the skip path fails the guard (negative).
3. **Given** the registered CTest properties, **When** the guard reads them, **Then** both schema tests carry the skip
   return code and their pass expression; a schema test without the skip return code fails the guard (negative).
4. **Given** the validator is present, **When** the guard runs, **Then** it also checks the validator on the planted
   invalid fixture (non-zero exit, element named) and on one valid fixture (exit 0); when the validator is absent this
   part is reported as not applicable in the guard output, never as passed.

### User Story 3 - The tooling is portable and the old script is gone (Priority: P2)

A maintainer reads the repository: the old PowerShell validator is deleted in the same change that switches the tests,
the test drivers and their CMake contain no `powershell`, `cmd`, COM, .NET or Windows API use, and libxml2 is
recorded as a development dependency (license and source) without being shipped.

**Why this priority**: the reason for the move; it does not change verdicts.

**Independent Test**: `git ls-files scripts/validate_musicxml.ps1` prints nothing; the guard's static checks pass.

**Acceptance Scenarios**:

1. **Given** the change is merged, **When** `git ls-files` runs, **Then** the PowerShell validator is not listed and
   `export.musicxml_xsd_dotnet` is not registered (its retirement is noted in the parity record).
2. **Given** the schema test drivers and the validator source, **When** the guard scans them, **Then** none contains
   `powershell`, `cmd /c`, `-ComObject`, `windows.h` or `System.Xml` (negative: a planted driver line with
   `powershell` fails the scan).
3. **Given** the license documents, **When** they are read, **Then** libxml2 is listed as a development (test-time)
   dependency with its MIT license and upstream source, and is not listed among shipped runtime components.

### Edge Cases

- libxml2 found but unusable with the MSVC toolchain (for example a MinGW import library): treated as absent, tests
  skipped with that reason.
- Validator given no files or a missing file: usage or input error, non-zero exit, never `VALID`.
- Schema directory missing a file: input error, non-zero exit.
- A document that carries the MusicXML DOCTYPE with a remote DTD system id: the DTD is not loaded and nothing is
  fetched; validation is by the schema only (same as the old MSXML behaviour).
- Several errors in one document: the first is reported with a count of the rest.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The schema tests `export.musicxml_xsd` and `mcp.export_musicxml_xsd` MUST validate every exported
  MusicXML document they produce against the vendored MusicXML 4.0 schema with the portable validator and pass only
  when all are valid and the planted invalid document is rejected.
- **FR-002**: The validator MUST print one line per file, `VALID <file>` or `INVALID <file> line <N>: <reason>`, where
  the reason of a schema error names the offending element; exit 0 only if all files are valid, 1 if any is invalid or
  unreadable, 2 on a usage error.
- **FR-003**: The validator MUST open no network connection: the schema imports `http://www.musicxml.org/xsd/xml.xsd`
  and `.../xlink.xsd` resolve to the vendored files, the document DTD is not loaded, and any other external reference
  is refused.
- **FR-004**: When libxml2 is not found (or is unusable with the toolchain) at configure time, both schema tests MUST be
  reported skipped by CTest (skip return code), with `SKIPPED: <reason>` printed, and MUST NOT print their pass line.
- **FR-005**: The guard `governance.r6_musicxml_xsd_skip_reason` MUST check FR-004 by running both drivers on the
  forced skip path and by reading the registered test properties, and MUST check the validator on the planted invalid
  and one valid fixture when the validator exists.
- **FR-006**: The PowerShell validator MUST be deleted in the same commit that switches the tests; the `_dotnet`
  variant MUST be retired with a note in the parity record; the test names of FR-001 stay unchanged.
- **FR-007**: The new validator source, the drivers and their CMake MUST use standard C++20, CMake and CTest only (no
  `powershell`, `cmd`, COM, .NET or Windows API); the validator MUST NOT link into the Qt-free core library or the Qt
  GUI targets.
- **FR-008**: libxml2 MUST be found by the build system's standard package lookup only and never downloaded or
  installed by the build; it MUST be recorded in the license documents as a development dependency (license, upstream
  source) and MUST NOT be added to the shipped package.
- **FR-009**: A parity record MUST list, for the current exports and the planted invalid files, the old validator's
  verdicts and the new validator's verdicts (or, where libxml2 is absent on the recording host, the skip path and the
  old verdicts), named `.autonomy/evidence/MG-860/parity.md`; evidence files carry no credentials and no user home
  paths (paths are relative to the repository).
- **FR-010**: The feature MUST NOT contact any provider or change the product's offline behaviour: zero outbound
  connections from the validator, the drivers and the guard, 0 USD spend, no product source change.

### Key Entities

- **Validator verdict**: per file `VALID` or `INVALID` with line and reason; aggregate exit code.
- **Skip reason**: a one-line text computed at configure time saying why the validator is unavailable.
- **Planted invalid fixture**: a committed small MusicXML document with one element the schema does not allow.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a host with libxml2, 100% of the documents the old validator accepted (4 CLI presets + 1 change
  fixture; at least 4 MCP documents) are accepted, and 100% of the planted invalid documents are rejected with the
  element named.
- **SC-002**: On a host without libxml2, 0 of the 2 schema tests count as passed; both are reported skipped with a
  reason.
- **SC-003**: `ctest --preset windows-msvc-release -N -R "^(export\.musicxml_xsd|mcp\.export_musicxml_xsd|governance\.r6_musicxml_xsd_skip_reason)"`
  lists exactly 3 tests and the run reports no failure (pass or skip for the two schema tests, pass for the guard).
- **SC-004**: 0 occurrences of `powershell`, `cmd /c`, COM or Windows API in the new validator, drivers and their
  CMake; the old script is no longer tracked.
- **SC-005**: Evidence under `.autonomy/evidence/MG-860/` names the command, exit code, log sha256 and revision, and the
  parity record exists.

## Assumptions

- The recording host may lack an MSVC-usable libxml2; then parity is shown for the skip path and the old validator's
  verdicts, plus (informational) the verdicts of libxml2's own command-line checker if one is installed, which uses
  the same schema engine.
- MSXML-accepted documents are exactly those the current `export.musicxml_xsd` and `mcp.export_musicxml_xsd` produce
  (the tests pass on main today).
- The exit code used for skipping is 77 (the common automake convention); no product exit code changes.
- Out of scope (P2): Debug builds, provider calls, paper edits, ledger writes, pushes and releases.
