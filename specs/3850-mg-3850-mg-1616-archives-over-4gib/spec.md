# Feature Specification: Portable archives over 4 GiB (MG-3850, MG-1616 part 3)

**Feature Branch**: `feat/g-splits-2` (spec directory `3850-mg-3850-mg-1616-archives-over-4gib`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3850 (split from MG-1616 by the lead under owner decision 322). Scope: "Raise the portable archive
export cap and the import limit above 4 GiB together, using the in-house ZIP64 of MG-1282 and MG-3814. This reverses
slice-1 FR-005 by design. The large round-trip test needs about 13 GiB of free disk and skips with a stated reason when
it is short". Acceptance AC-1: "an archive over 4 GiB exports and imports with identical version hashes; with too little
disk the test skips and says why; a planted 32-bit size field is caught".

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Where does the real round-trip test run? → A: In the Qt workspace test program set (it needs the song database), as `test_workspace_archive_large`, labelled `full`, serial, with a one-hour timeout; the gate's product step does not run it, CI's full run does.
- Q: What does the size refusal say now? → A: `ws.archive.too_large` with "the archive would exceed 64 GiB" (the default cap), else "the archive would exceed the size limit"; the import refusal keeps `ws.archive.limit` and its message.
- Q: How much free space is required and where is it measured? → A: 14 GiB in the test's temporary folder, measured once before any file is written; equal counts as enough.
- Q: Is the planted 32-bit check run on every build? → A: Yes: it uses small files with the test-only threshold lowered, in the existing every-run container check, so it needs no disk.
- Q: Does a version keep the same identifier and content hash after import? → A: Yes: "identical version hashes" means each revision's identifier and content hash and the stored-data digest are equal before and after.

## What already exists (MG-353, MG-354, MG-1282, MG-1616 slice 1, MG-3814)

- The archive file format holds entries and archives past 4 GiB (the large-archive records of slice 1); the writer
  writes them when its caller raises the size cap, and the reader reads them when its caller raises the import limit.
- Export refuses an archive over 4 GiB - 1 before writing anything, because import would refuse it (slice-1 FR-005: the
  default import limit stays 4 GiB - 1). The import's total-size check is 8 GiB and each asset may be at most 1 GiB.
- A real over-4-GiB container test exists (`core.archive_container_zip64_large`, `full` set, skips under 8 GiB free); it
  also checks that the default writer refuses and the default reader refuses such an archive.
- No test exports a real song workspace over 4 GiB and imports it back.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A musician exports and imports a song past 4 GiB (Priority: P1)

A musician whose song holds large licensed assets (renders, stems) exports a portable archive bigger than 4 GiB and opens
it on another machine. Today export refuses. After this feature the archive is written and imports as a new workspace
with every version unchanged.

**Why this priority**: It is the acceptance of the id and what makes slice 1 useful to a person.

**Independent Test**: export a song whose assets bring the archive past 4 GiB, import it, compare every version.

**Acceptance Scenarios**:

1. **Given** a song workspace with several versions and two branches and assets totalling more than 4 GiB (each asset
   within the per-asset limit), **When** it is exported with the default settings, **Then** the archive is written,
   is larger than 4 GiB, and its directory reports every entry's true size and position.
2. **Given** that archive, **When** it is imported with the default settings, **Then** the new workspace has the same
   revisions (identifiers and content hashes), the same branches, the same stored-data digest and the same workspace id,
   and every asset has the same bytes (SHA-256).
3. **Given** an archive larger than the new limit, **Then** export refuses before writing anything (`ws.archive.too_large`)
   and import refuses before extracting (`ws.archive.limit`), as today with the old limit.

### User Story 2 - The large test protects the disk (Priority: P1)

The person running the tests must never find their disk filled by them.

**Acceptance Scenarios**:

1. **Given** less free space in the test's temporary folder than the test needs, **When** the large round-trip test
   runs, **Then** it writes nothing, passes as skipped and prints why: the free space found and the space needed, both
   in GiB.
2. **Given** enough space, **When** the test ends (passing or failing), **Then** every file it made is deleted, and it
   prints the free space before and after.

### User Story 3 - A 32-bit size field is caught (Priority: P1)

A writer that put a 4-GiB-truncated size or position in a 32-bit field would silently corrupt the archive. The reader
must refuse such an archive, and a check must prove it.

**Acceptance Scenarios**:

1. **Given** an archive in the large form where one entry's 32-bit size field has been planted with a real (truncated)
   value instead of the "see the large record" marker, **When** it is read, **Then** it is refused with
   `ws.archive.format` before anything is extracted.
2. **Given** the same plant on the 32-bit position field, **Then** the same refusal.
3. **Given** the real over-4-GiB export, **Then** every entry whose size or position reaches 4 GiB carries the marker in
   its 32-bit fields and its true value in the large record.

### Edge Cases

- An archive under 4 GiB is written byte-for-byte as before (the large form appears only where needed).
- The per-asset limit (1 GiB) and the entry-count limit stay; only the whole-archive limits move.
- Export verifies the archive by reading it back; that read uses the same new limit, so a large archive passes its own
  check.
- A test run on a machine with the space just at the threshold is treated as enough (greater or equal).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The default export size cap and the default import archive limit are raised together to one shared limit
  of 64 GiB; the import's total-size check is raised to the same value. This reverses MG-1616 slice-1 FR-005 by design.
- **FR-002**: The per-asset limit, the database (snapshot) limit, the entry-count limit, the name-length limit, the
  manifest limit and the ratio check are unchanged.
- **FR-003**: Archives that need no large records stay byte-identical to today's; existing archive tests and fixtures do
  not change.
- **FR-004**: The reader refuses, with `ws.archive.format`, an entry that carries a large-record extra field while its
  32-bit size, stored size or position field holds a value other than the marker, and an entry whose 32-bit fields
  disagree with the large record.
- **FR-005**: A real round-trip test exports and imports a song workspace past 4 GiB with the default settings and
  compares revisions, branches, stored-data digest, workspace id and asset hashes; it runs in the `full` set, serially,
  needs 14 GiB free (checked first), skips with the reason when short, and deletes its files at the end.
- **FR-006**: The container test's large mode is updated: the default writer now writes the over-4-GiB container and the
  default reader reads it; a container over the new limit is still refused (checked with a lowered limit, no extra disk).
- **FR-007**: A planted-field check (small files, every run) covers the plants of US3-AS1 and AS2.

### Key Entities

- **Portable archive limit**: the one size limit shared by export and import (64 GiB).
- **Large-record marker**: the 32-bit value that says "see the large record".

## Success Criteria *(mandatory)*

- **SC-001**: One archive over 4 GiB exports and imports with 100% of revisions, branches and asset hashes identical.
- **SC-002**: With too little disk the large test writes 0 bytes and states the free and needed space.
- **SC-003**: 2 of 2 planted 32-bit fields (size, position) are refused.
- **SC-004**: All archives under 4 GiB are byte-identical to before (existing archive tests pass unchanged).
- **SC-005**: After the large test, its folder and every file in it no longer exist; the free space before and after is
  printed (other programs on the machine may change it, so it is reported, not compared).

## Assumptions

- 64 GiB is a ceiling against hostile or runaway archives, not a promise of tested size: only a 4-5 GiB archive is
  tested for real. Larger archives use the same records.
- The needed space is about 13.5 GiB (one 0.9 GiB source file used for five assets, the 4.5 GiB archive, the import's
  4.5 GiB staging copy and the imported assets); 14 GiB is required to leave a margin.
- Nothing is downloaded; the test makes its own data.
