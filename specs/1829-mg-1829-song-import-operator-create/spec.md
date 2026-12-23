# Feature Specification: A song exported as JSON imports back as the same song

**Feature**: MG-1829 | **Created**: 2026-12-22 | **Status**: Draft
**Source**: CAP-0325, source unit P-E-0033. Nearest: none named. Related: MG-1830, MG-1831 and MG-1607 change the same import command (`cmdImport`); merge note, different lines.

## Background

An operator exports a song with `midigenesis_ws export DIR --out song.json` (the song's exact score as JSON) and later imports that file into a
new song folder. Today the import reads every `.json` file as an MGL plan, so the score JSON fails as a plan with errors that do not say what it
is. The operator expects either the same song back or a clear hint.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Which title does the imported song get? → A: The score's title; when it is empty, the file name without extension (as every import does); `--title` still overrides
- Q: Do other importers (studio commands that read a source file) get the score reader too? → A: No; only `midigenesis_ws import` detects a score JSON (and any caller that names the `score` format); studio commands that treat `.json` as an MGL plan stay unchanged (revised at checklist review: studio commands branch on the plan format)
- Q: How is the import recorded in the history? → A: As a manual-edit commit with the reason "import score <file name>", like a project import; a lock change when the locks differ

## User Scenarios & Testing

### User Story 1 - Round trip (Priority: P1)

**Why this priority**: it is the acceptance line.

**Independent Test**: create a song with notes, export it as JSON, import the file into a new folder, compare score hashes.

**Acceptance Scenarios**:

1. **Given** a song exported with `--format json`, **When** the file is imported into a new folder, **Then** the new song's main version has the
   same score hash as the exported version, and the import reports the source format as `score`.
2. **Given** that import, **When** it is exported as JSON again, **Then** the bytes equal the first export.
3. **Given** an MGL plan written as JSON (`.json`), **When** it is imported, **Then** it is read as a plan exactly as today.

### User Story 2 - Hint when the score JSON cannot be read (Priority: P1)

**Independent Test**: import a score JSON with a schema version newer than this build, and one with a broken track.

**Acceptance Scenarios**:

1. **Given** a JSON file whose `schema` is `midigenesis.composition` but that this build cannot read, **When** it is imported, **Then** the import
   refuses with code `ws.import.score`, exit 2, a message naming the reason and the hint "export the song again with this version, or import its
   .mgproj or .mid file", and no folder is created.

### Edge Cases

- A JSON file that is neither a score nor a plan: read as a plan, as today (the plan errors are shown).
- `--format score` names the format explicitly for a file of any extension.
- A score JSON with locks: the locks are kept, as for any import (the commit is a lock change when locks differ).

## Requirements

### Functional Requirements

- **FR-001**: A `.json` file whose top-level `schema` is `midigenesis.composition` MUST be imported as a score, giving a main version with the same
  score hash as the file's score.
- **FR-002**: `--format score` MUST select this reader for any file; the format list in the usage text and refusals MUST name it.
- **FR-003**: A score JSON this build cannot read (a `schemaVersion` above this build's, or content the score reader refuses) MUST be refused with `ws.import.score`, exit 2, the reason and the hint, before the target is
  touched.
- **FR-004**: Every other `.json` file MUST be read as an MGL plan exactly as today.
- **FR-004a**: The song title MUST be the score's title, else the file name without extension; `--title` overrides it; the commit reason is
  "import score <file name>".
- **FR-005**: The import's `migration.from_format` MUST be `score` for this reader; stored projects and existing imports replay unchanged.

### Key Entities

- **Score JSON**: the canonical score document written by `export --format json` (`schema` `midigenesis.composition`, `schemaVersion`).

## Success Criteria

- **SC-001**: Export, import, export gives byte-equal JSON and equal score hashes, 1 of 1.
- **SC-002**: An unreadable score JSON gives exit 2 with the hint and leaves 0 new folders.
- **SC-003**: Every existing MGL JSON import test passes unchanged.

## Assumptions

- The test is offline, in temporary folders; no provider call or spend.
- No new stored field; the score is stored as any imported score.
