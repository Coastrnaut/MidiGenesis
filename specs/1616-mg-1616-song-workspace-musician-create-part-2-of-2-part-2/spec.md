# Feature Specification: Portable archives past 4 GiB (MG-1616, AC-2 first slice)

**Feature Branch**: `feat/g-workspace` (group branch; spec folder
`specs/1616-mg-1616-song-workspace-musician-create-part-2-of-2-part-2`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-1616 "song workspace, musician: create (part 2 of 2), portable archive (size and encryption)"
(source CAP-0224). AC-2 (AC-5 and AC-6 merged into it): a compact archive of a long history is smaller than the
snapshot, imports with identical version hashes, and archives over 4 GiB, with compression and optional encryption,
round-trip intact. Test `backlog.cap_0224.ac02_archive_compact_large_encrypted_round_trip` [fail: the writer truncates
at 4 GiB, or import changes a version hash].

## Scope of this pass

The first slice of AC-2, a foundation only: the archive file format can hold entries and archives larger than 4 GiB, in
the writer (when a caller raises its size cap) and the reader (when a caller raises its import limit). **Nothing changes
for a musician yet**: export still refuses an archive over 4 GiB before writing it, because import would refuse it.
The other parts are proposed to the
lead as a split, and the ledger test name above stays unclaimed until they land:

- Compression (the repository has no compression library; adding one is a dependency decision).
- Optional encryption (algorithm and key handling need an owner decision under the credential rules).
- Compact history (an archive of a long history smaller than the snapshot, with identical version hashes on import).
- Raising the default export cap and import size limit above 4 GiB, together (a policy change; this is what makes large
  archives available to a musician).

## Clarifications

### Session 2026-12-20

Autonomous run; reversible lead defaults.

- Q: When an entry needs the large form, which of its fields move to the large record? → A: All three (size, stored
  size and position) in the directory and both sizes in the local header, each 32-bit field set to "see the large
  record"; the entry declares format version 4.5. Simple and valid under APPNOTE 4.5.3.
- Q: What does the real over-4-GiB test do on a machine without the disk space? → A: It runs only in the `full` set and
  reports a skip (passes with the word "skipped") when under 8 GiB is free in the temporary folder.
- Q: Is "the threshold" an option of the product? → A: No. It is a test-only parameter of the writer with the default
  4 GiB - 1; no command, setting or file exposes it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A large archive is written and read back intact (Priority: P1)

An archive past 4 GiB is written in full when the caller allows that size, any ZIP tool can list it, and MidiGenesis
reads every entry back with the same bytes. With the default sizes, export refuses it up front, as today.

**Why this priority**: The format is what the other parts of AC-2 build on.

**Independent Test**: `core.archive_container_zip64` (planted: the large-archive threshold is lowered for the test so
the large-archive records are written for small files) and `core.archive_container_zip64_large` (one real 4.2 GiB
archive, `full` test set).

**Acceptance Scenarios**:

1. **Given** entries whose sizes or positions pass the large-archive threshold, **When** the archive is written and read
   back, **Then** every entry has its declared size, position and checksum and extracts to the same bytes.
2. **Given** an archive under the threshold, **When** it is written, **Then** its bytes are identical to what the
   current writer produces (no large-archive records).
3. **Given** a damaged large-archive record (the pointer to it is wrong, or its sizes disagree with the entry), **When**
   it is read, **Then** it is refused as a malformed archive (`ws.archive.format`) and nothing is extracted.

### Edge Cases

- An entry exactly at the threshold uses the large-archive form (the 32-bit fields hold "see the large record").
- Only the entries that need it carry a large-archive record; the archive end gets one when any position or size passes.
- More than 65,534 entries are out of scope (the import limit is 256 entries).
- The import limit stays at 4 GiB - 1 by default; a caller may raise it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the caller's size cap allows it, the writer MUST write archives and entries larger than 4 GiB without
  truncating them, using the standard ZIP large-archive (ZIP64) records. The default cap MUST stay the default import
  limit (4 GiB - 1); a larger archive is refused with `ws.archive.too_large` before anything is written.
- **FR-002**: Archives whose every size and position stays under the threshold MUST be byte-identical to today's.
- **FR-003**: The reader MUST accept large-archive records in the archive end, the directory and the local headers,
  and report 64-bit sizes and positions.
- **FR-004**: The reader MUST refuse inconsistent large-archive records (wrong pointer, wrong signature, missing record
  when a field says "see the large record", sizes differing between directory and local header) as `ws.archive.format`.
- **FR-005**: The default import limit and every other import check stay as they are.
- **FR-006**: The writer threshold can be lowered for tests only (a writer parameter, default 4 GiB - 1); no
  command, setting or file exposes it.
- **FR-007**: An entry in the large form carries all three of its sizes and position in the large record and declares
  format version 4.5; the archive end gets the large end record and its locator when any entry is in the large form
  or the directory position or size passes the threshold.

### Key Entities

- **Large-archive records**: the ZIP64 end record, its locator, and the per-entry extended-size field.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: An archive over 4 GiB round-trips with 100% of entries byte-identical.
- **SC-002**: 0 byte changes in archives under the threshold.
- **SC-003**: 100% of the planted damaged records are refused.

## Assumptions

- The real over-4-GiB test needs about 6.3 GiB of temporary disk (a 2.1 GiB source and the 4.2 GiB archive) and runs
  only in the `full` set.
- The format follows PKWARE APPNOTE 4.3.14-4.3.15 and 4.5.3.
