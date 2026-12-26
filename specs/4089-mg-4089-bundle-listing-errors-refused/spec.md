# Feature Specification: An evidence bundle is never called complete when a folder could not be read

**Feature Branch**: `feat/mg-4089-5003-5004-evidence-lists`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4089, research's sentences AC-1, AC-1b, AC-3 and AC-4 of 2026-12-25, and the lead: "a bundle that is incomplete never replaces an earlier one."

## Clarifications

### Session 2026-12-26

Answered with documented defaults under the owner's standing rule for reversible choices.

- Q: What happens to an earlier bundle in the same place? → A: It stays byte for byte, and the message says that it is from an earlier run. It is never deleted or replaced by an incomplete one.
- Q: May the bundle be written with a mark "incomplete" instead? → A: No. The command refuses. A marked bundle could still be taken for the proof of the run.
- Q: Is a link to a missing file an entry whose kind can't be read? → A: Yes. A name that is gone altogether by the time it is looked at is not.
- Q: Does the lineage check read subfolders of its folder? → A: No, as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An incomplete run is not bundled (Priority: P1)

A researcher bundles a run folder. One entry's folder can't be read, for example because of its access rights. Today the bundle silently leaves out that entry and everything listed after it, is
reported as `bundled` and `verified`, and replaces the good bundle from before. The command must refuse, name the folder and leave the earlier bundle alone.

**Why this priority**: The bundle is the proof of a run. A false "verified" can't be noticed later, and the good copy is gone.

**Independent Test**: A made-up run E-01, E-02, E-03 with a good bundle; take away the right to list E-02; bundle again.

**Acceptance Scenarios**:

1. **Given** a run with E-01, E-02 and E-03 whose folder E-02 can't be listed, **When** `bundle write` runs, **Then** it ends with exit 3 and `evidence.io.list`, names `E-02`, and writes no file.
2. **Given** the same run with an earlier `bundle.zip` and `bundle-manifest.json`, **When** it runs, **Then** both files are byte for byte the same, and the message says that they are from an earlier run.
3. **Given** an entry whose kind can't be read, **When** `bundle write` runs, **Then** it refuses in the same way and names that entry.
4. **Given** the right is given back, **When** `bundle write` runs again, **Then** all files are bundled and the result is the same as before the fault.

---

### User Story 2 - A partial lineage check gives no result (Priority: P2)

A researcher checks the lineage records of a bundle. If the folder of the records can't be listed to its end, the check may have seen only a part. It must not say `lineage_ok`.

**Why this priority**: It hides missing records, but changes no file.

**Independent Test**: A folder of three good records whose listing fails after the first one.

**Acceptance Scenarios**:

1. **Given** three good records and a listing that fails after the first, **When** `lineage check` runs, **Then** it ends with exit 3 and `evidence.io.list` and gives no outcome.
2. **Given** a lineage folder that can't be listed at all, **When** `lineage check` runs, **Then** it ends in the same way, not with `lineage_broken` and 0 records.

### Edge Cases

- The run folder itself can't be listed: refused, not called "empty".
- A deep folder (`E-02/logs/raw`) can't be listed: the message names this folder, not only the entry.
- A link to a file that is gone: its kind can't be read, so it is refused. A file that disappears during the listing (such as a temporary file) is not in the run any more and is left out.
- A listed file can't be read: refused before anything is written, with `evidence.io.read` and the name of the file.
- Temporary files (`*.tmp`) and the earlier bundle's own two files are left out, as today.
- `run-all`: only its bundle step fails. The run's own files stay, and a resumed run tries the bundle again.
- Folders behind a link are not entered, as today (see Assumptions).
- A subfolder of the lineage folder is not read, as today.
- More than 65,535 files: refused as today (`evidence.io.zip64`), nothing written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `bundle write` MUST end with exit 3 and `evidence.io.list` when any folder below the run folder, or the run folder itself, can't be listed to its end, or when the kind of an entry can't be read.
- **FR-002**: The message MUST name the folder or entry with its path below the run folder.
- **FR-003**: After this refusal no file may have been written, changed or deleted. An earlier `bundle.zip` and `bundle-manifest.json` MUST stay byte for byte. When one is there, the message MUST say that it is from an earlier run.
- **FR-004**: `lineage check` MUST end with exit 3 and `evidence.io.list`, without an outcome, when the lineage folder can't be listed to its end.
- **FR-005**: A readable run MUST give the same bundle, byte for byte, as before this change. Bundles that exist MUST NOT be changed by it.
- **FR-006**: The behaviour for a run without an executable, a record that is not JSON, changed seeds or command lines, a repeated table id and more than 65,535 files MUST be fixed by tests with fixed expected results.

### Key Entities

- **Run folder**: the entries of a run, each a folder with its result, manifest and attempts.
- **Bundle**: one file with all files of the run and their hashes, and a copy of its manifest beside it.
- **Lineage record**: which run and which result a table or number comes from.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every folder that can't be listed, 0 bundles are written and 0 earlier bundles are changed.
- **SC-002**: The person can name the folder at fault from the message alone.
- **SC-003**: 100% of the readable made-up test runs give the same bundle as before.
- **SC-004**: A partial lineage check never gives `lineage_ok` or `lineage_broken`.

## Assumptions

- Other walks of the evidence tool with the same fault are MG-5003. The wrong hash in lineage records is MG-5004. All three are built on one branch.
- Folders behind a link are left out without a word today. This is a separate question for research and is not changed here.
- The bundle and its manifest are two files. A stop between them leaves a complete new bundle beside the old manifest; `bundle verify` reads the one inside the bundle. This is not changed.
- Tests use made-up folders only. No real run folder is read or bundled.
