# Feature Specification: Hashed research and evidence files keep their hash in a Windows checkout

**Feature Branch**: `feat/g-leftovers`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2003 (build, gate and release, system: create). Ledger AC-1: .gitattributes pins the hashed research design
files and the hashed evidence JSON to eol=lf, so a Windows checkout hashes each file the same as its blob. Test
`governance.hashed_files_lf` [fail: a Windows checkout converts a design file to CRLF and its hash differs from the
recorded one].

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), open to the lead's review.

- Q: Which files are "hashed research design files and hashed evidence JSON"? → A: Every tracked file under `docs/lab` every tracked JSON file under `scripts/experiments` and every JSON file in an `evidence` folder of `specs` (FR-001). A list of single names would miss the next design file; the design files of the source idea live on the research branch and will arrive under `docs/lab`.
- Q: What about records that hold the hash of the converted (CRLF) form of a file? → A: They stay as written. The live checks of these files ignore the line-end form; the other records are dated text about a past run (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A Windows checkout gives the recorded hash (Priority: P1)

A researcher on Windows checks out the repository with Git's usual Windows setting, hashes a design file or an evidence
file, and compares the result with the hash recorded in the repository. The two must be the same.

**Why this priority**: it is the acceptance criterion. A converted file has another hash, and a frozen design then looks
as if somebody had changed it.

**Independent Test**: make a checkout with the Windows setting in a scratch folder and compare every file with the
content that the repository stores.

**Acceptance Scenarios**:

1. **Given** the Windows setting for line ends, **When** the files of the scope are checked out, **Then** each file is
   byte for byte the content stored in the repository.
2. **Given** a file of the scope with a hash in the frozen-path table, **When** it is checked out with the Windows
   setting, **Then** its hash is the recorded one.
3. **Given** a design file whose line-end rule is missing, **When** the check runs, **Then** it fails and names the file.

---

### User Story 2 - Nothing stored changes (Priority: P1)

The rule only says how files are written to disk. The maintainer needs proof that no stored content and no recorded
hash changed.

**Independent Test**: let Git compute the stored form of every tracked file again under the new rules and compare.

**Acceptance Scenarios**:

1. **Given** the new rules, **When** Git stores every tracked file again, **Then** the result is the same tree.
2. **Given** a file that is stored with CRLF on purpose, **When** it is checked out, **Then** it still has CRLF.

### Edge Cases

- Binary files under `docs/lab` (PDF, images) are never converted.
- A file with a more exact rule elsewhere keeps that rule.
- The check gives the same result on Windows, Linux and macOS, whatever the person's own Git setting is.
- The check runs in a folder that is not a Git checkout or without Git: it is not registered there, and the
  configuration says so.
- Holdout material is not tracked and is not in the scope; the check never opens it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST pin the text files under `docs/lab`, the JSON files under `scripts/experiments` and the
  JSON files in the `evidence` folders under `specs` to LF line ends in every checkout.
- **FR-002**: The pin MUST NOT convert a binary file, and MUST NOT override a more exact rule that exists.
- **FR-003**: A check MUST make a Windows-style checkout of the scope in a scratch folder and MUST fail, naming each
  file, when a file's bytes differ from the stored content.
- **FR-004**: The check MUST compare the recorded hash of every file of the scope that the frozen-path table lists.
- **FR-005**: The change MUST NOT alter any stored content or any recorded hash.
- **FR-006**: The check MUST prove itself in the same run: a planted repository without the pin is refused, and the same
  repository with the pin passes.
- **FR-007**: The product gate MUST run `governance.hashed_files_lf`.

### Key Entities

- **Scope**: the tracked files under the three path rules of FR-001.
- **Frozen-path table**: the existing list of paths with recorded hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the files of the scope have the same bytes in a Windows-style checkout as in the repository.
- **SC-002**: Storing all tracked files again under the new rules gives the same tree identifier.
- **SC-003**: With the pins removed, `governance.hashed_files_lf` fails and names at least one design file.
- **SC-004**: The existing checks of frozen files and policies give the same results as before.

## Assumptions

- "Windows setting" is Git's `core.autocrlf=true`, the default of the Windows installer.
- Files that Git already has on disk change to LF only when they are checked out again; the quickstart says how.
- Test fixtures and oracles with recorded hashes have rules of their own or stay as they are; they are not research
  design files. A few source files named in old records are not pinned either.
- Python scripts stay outside the scope: the criterion names design files and JSON, and one expected-output record
  still holds the converted form of a script.
- The check reads tracked files only, sends nothing and needs no network.
