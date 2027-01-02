# Feature Specification: A lineage record holds the hash of the file it names

**Feature Branch**: `feat/mg-4089-5003-5004-evidence-lists`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5004, research's sentence AC-2 of 2026-12-25.

## Clarifications

### Session 2026-12-26

Answered with documented defaults under the owner's standing rule for reversible choices.

- Q: What is the entry name of a file other than result.json? → A: `r6:result/<path>`. `<folder>/result.json` keeps `r6:result/<folder>`, so that existing records stay as they are.
- Q: Is a run recorded again for each of its named files? → A: No, once.
- Q: What happens to records with a wrong hash that exist already? → A: They are not changed. The check calls them broken, and the engineering lead is told if one is found.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The record is true for every file (Priority: P1)

A researcher lists the files behind a table or a number of the paper and writes the lineage records. A list may name a file other than `result.json`, such as `E-81/notes.txt`. Today the record then
holds the path of the notes with the hash of `result.json`. If the list names both files of one run, one of them is lost. Each named file must have its own entry with its own hash.

**Why this priority**: The record exists to prove where a number comes from, and it says something false.

**Independent Test**: Write and check the records of a made-up bundle for the lists [notes], [result, notes] and [notes, result].

**Acceptance Scenarios**:

1. **Given** a list that names `E-81/notes.txt`, **When** the record is written, **Then** it holds that path with the hash of `notes.txt` as it is in the bundle.
2. **Given** a list that names `E-81/result.json` and `E-81/notes.txt`, in either order, **When** the record is written, **Then** it holds both files, each with its own hash.
3. **Given** the records of 1 and 2, **When** `lineage check` runs on the same bundle, **Then** the outcome is `lineage_ok`.
4. **Given** a list that names only `result.json` files, **When** the record is written, **Then** it is byte for byte the same as before this change.

### Edge Cases

- `notes.txt` changes and the bundle is made again: `lineage check` says `lineage_broken` and names that file's entry.
- A file deeper in the run (`E-81/logs/a.txt`): it has its own entry with the whole path.
- A named file that is not in the bundle: refused, as today.
- A number whose value is in a file other than `result.json`: the same rule.
- Records written before with a wrong hash: they are not changed. `lineage check` calls them broken, as today; writing them again repairs them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `lineage write` MUST record for each named file the hash of that file as it is in the bundle.
- **FR-002**: `<folder>/result.json` MUST keep the entry name `r6:result/<folder>`. Any other file MUST have the entry name `r6:result/<path>`.
- **FR-003**: A record that names only `result.json` files MUST stay byte for byte as before.
- **FR-004**: What belongs to the run (its manifest, entry, fixtures, seeds, programs and commands) MUST be recorded once for each run, also when several of its files are named.
- **FR-005**: `lineage check` MUST give `lineage_ok` for freshly written records on the same bundle, and MUST name the entry of a file whose hash differs.
- **FR-006**: No existing record may be changed except by writing it again on request.

### Key Entities

- **Table list**: the tables and numbers of the paper, each with the files behind it.
- **Lineage record**: one record for each table or number, with the files, their hashes and the runs that made them.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every named file, the recorded hash is the hash of that file.
- **SC-002**: For each of the three lists, 100% of the named files are in the record.
- **SC-003**: The committed reference record is unchanged.

## Assumptions

- The only table list in the repository names `result.json` files only, so no committed record is affected.
- MG-4089 and MG-5003 are on the same branch and don't depend on this feature.
- The records keep their schema number: names and fields are unchanged, only the entry names of files that had a false entry before are new.
