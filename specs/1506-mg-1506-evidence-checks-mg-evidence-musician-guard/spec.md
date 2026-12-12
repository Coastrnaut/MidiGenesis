# Feature Specification: Check kept songs and split bundles without joining them

**Feature Branch**: `feat/b1000-evidence-1` (ledger id MG-1506)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1506 AC-1: keep the AC (missing, unlisted and altered files listed, bundles checked
without joining) and add: the check is read-only (never repairs, rewrites or joins), reads index.csv or SHA256SUMS,
checks split bundle parts and the zip manifest roots without writing a joined copy, and never lists or opens sealed-set
folders. Only the bundle-part check is new beyond MG-1044."

## Background

Kept songs lie in folders with a list of their hashes: `index.csv`, or a `SHA256SUMS` file. Large result bundles were
split into parts (`bundle.zip.part-00`, `-01`, ...) with a parts list beside them. MG-1044 already compares an `index.csv`
with its folder. It cannot read `SHA256SUMS`, and nobody can check a split bundle without first joining it by hand.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible decisions, nobody was asked).

- Q: A new command or the existing one? → A: The existing `kit verify`, with a second list format and one new option for
  a bundle folder. Its current inputs and results stay the same.
- Q: What is a sealed-set folder? → A: Any file or folder with "holdout" anywhere in its name, in any letter case.
- Q: May the check say that it skipped such a folder? → A: It gives a count only, never a name.
- Q: May a joined bundle exist in memory? → A: Yes. "Without joining" is about files: nothing is written.
- Q: What if both the whole bundle and its parts are there? → A: Both are checked against the same recorded hash.
- Q: Which lists of song folders have other columns? → A: Song indexes written by the runs have the columns `path` and
  `sha256` among others, without a size. They are accepted; the size is then not compared.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check a split bundle where it lies (Priority: P1)

A musician has a bundle in parts and wants to know that it is complete and unchanged.

**Why this priority**: this is the part that does not exist today.

**Independent Test**: CTest `evidence.kit_records_bundle_parts`.

**Acceptance Scenarios**:

1. **Given** a folder with a correct parts list and all parts, **When** the check runs, **Then** it passes and says how
   many parts and how many files inside the bundle were checked.
2. **Given** one part with a changed byte, **When** the check runs, **Then** it fails and names that part.
3. **Given** a missing part, or a part that is not in the list, **When** the check runs, **Then** it fails and names it.
4. **Given** parts that are right but a bundle whose inner list has a wrong hash or root, **When** the check runs,
   **Then** it fails and names the file inside the bundle or the root.
5. **Given** any of these runs, **When** it ends, **Then** the folder has the same files with the same bytes as before.

---

### User Story 2 - Check songs against SHA256SUMS (Priority: P2)

A musician checks a song folder whose list is a `SHA256SUMS` file.

**Why this priority**: the same check exists for the other list format.

**Independent Test**: CTest `evidence.kit_records_sha256sums`.

**Acceptance Scenarios**:

1. **Given** a `SHA256SUMS` list and its folder, **When** one song is altered, one is missing and one is not listed,
   **Then** the check fails and names all three with the kind of fault.
2. **Given** an altered song with the same name and the same size, **When** the check runs, **Then** it is still found.

---

### User Story 3 - Sealed folders stay sealed (Priority: P1)

**Why this priority**: a check that opens the sealed set does damage that cannot be undone.

**Independent Test**: CTest `evidence.kit_records_sealed_names`.

**Acceptance Scenarios**:

1. **Given** a song folder that contains a folder with a sealed name, **When** the check runs, **Then** no output names
   it, its files are not opened and the result gives the number of skipped entries.
2. **Given** a list row or a bundle entry with a sealed name, **When** the check runs, **Then** the same holds.
3. **Given** a folder argument that itself has a sealed name, **When** the check starts, **Then** it is refused.

### Edge Cases

- A parts list without a `whole` line, with an unreadable line or with parts out of order: a finding.
- Parts without a parts list: a finding, the parts are not guessed at.
- A parts list with a `whole` line and no `part` line: a finding, and the empty text is still compared with the `whole` line.
- A parts list that names an entry with a sealed name: the line is counted as skipped. Nothing of it is printed, opened or
  compared, also when it is the `whole` line.
- An entry with a sealed name that makes the archive unreadable: the finding gives its number in the archive, not its name.
- A file listed twice, also under another spelling or through a link: a finding.
- An empty `SHA256SUMS`: a finding. An `index.csv` without rows stays allowed, because a run can end without a file.
- A listed file, a folder or a bundle part that is a link to a place outside the folder or to a sealed place: refused
  before any song is opened.
- Only the small `bundle.zip.sha256` file is there, without bundle or parts: a finding.
- A list file that does not exist: an error, never a pass.
- A list row that points outside the folder: refused before any file is opened, as today.
- The joined bytes are not a readable bundle: a finding that names the bundle.
- Other files beside a bundle, such as a note for people: not part of the check and not reported.
- A part is missing or wrong: the files inside the bundle are then not checked, because the bytes are not the bundle.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST be read-only: it never repairs, rewrites, renames, joins to disk or creates a file.
- **FR-002**: The check MUST accept an `index.csv` (the three-column form of today, and any form whose header has `path`
  and `sha256`) and a `SHA256SUMS` file.
- **FR-003**: It MUST list every missing file, every file that is not listed and every file whose hash or, when the list
  has one, size differs.
- **FR-004**: For a bundle folder with a parts list it MUST check the size and hash of each part, report parts that are
  missing, not listed or out of order, and check the hash and size of the parts read one after another.
- **FR-005**: For a whole bundle, and for parts that passed FR-004, it MUST check the files inside against the bundle's
  own list, and both recorded roots.
- **FR-006**: If `bundle.zip.sha256` or a `bundle-manifest.json` lies beside the bundle, it MUST agree with the bundle.
- **FR-007**: The check MUST NOT open, list or name a file or folder with a sealed name; it reports how many were
  skipped. A sealed name in an argument MUST be refused before anything is read.
- **FR-010**: Before a song or a bundle file is opened, its real place, links followed, MUST be known. A place outside the
  folder of the check, or one with a sealed name in it, MUST be refused. The real place MUST NOT be printed.
- **FR-011**: A parts list without `part` lines, a file listed twice and an empty `SHA256SUMS` MUST be findings.
- **FR-008**: Any finding MUST end the check with the validation exit code; a missing list or an unreadable folder MUST
  end it with the input error code.
- **FR-009**: Results of today's calls MUST stay the same, apart from the added count of skipped entries.

### Key Entities

- **Parts list**: one `whole` line and one `part` line per part, each with hash, name and size.
- **Finding**: path, kind of fault, short detail.

## Success Criteria *(mandatory)*

- **SC-001**: Each planted fault (altered, missing, not listed, wrong root) is found and named, without any false finding
  on the clean folder.
- **SC-002**: The set of files and their hashes is the same before and after every run.
- **SC-003**: No output of any run contains a sealed name.

## Assumptions

- The parts list has the form used in the results repository since December 2026: `whole <hash> bundle.zip <n> bytes`,
  `part <hash> <name> <n> bytes`, and a free line starting with `rejoin:`.
- Memory for one bundle (the largest is below 1 GB) is available.
- Planted test data only; the results repository is not read by any test.
