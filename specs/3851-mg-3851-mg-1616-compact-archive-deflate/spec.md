# Feature Specification: Compact portable archive with in-house DEFLATE (MG-3851, MG-1616 part 4)

**Feature Branch**: `feat/g-splits-2` (spec directory `3851-mg-3851-mg-1616-compact-archive-deflate`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3851 (split from MG-1616 by the lead under owner decision 322). Scope: "A compact archive of a long
history, smaller than the snapshot, using a DEFLATE writer and reader built in-house (owner decision 321: no new
dependency). Encryption is not part of this id (owner question)". Acceptance AC-1: "a compact archive of a long history is
smaller than the snapshot and imports with identical version hashes; the in-house inflater reads standard DEFLATE test
vectors; a planted corrupt stream is refused".

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Where can the person choose the compact form? → A: In the library request and on the workspace command line (`midigenesis_ws export DIR --out FILE.mgarchive --compact`, archive format only; with another format it is a usage error, exit 2); the studio dialog and the studio CLI keep the stored form for now (a later id); their output stays byte-identical.
- Q: Which entries are compressed? → A: Every entry, the manifest included, when DEFLATE makes it strictly smaller; otherwise that entry is stored. The manifest stays first.
- Q: What is "the snapshot" that the compact archive must beat? → A: The snapshot database file the archive carries (the staged backup database, its size in bytes as written by the export).
- Q: How is a corrupt stream reported? → A: `ws.archive.deflate` with a short reason (for example "reserved block type", "distance too far back", "stream ends early", "more data than declared"); the partly written output file is removed.
- Q: Does the ratio limit change for compressed entries? → A: No: the existing limit (100) applies; a long history that would compress more than 100 to 1 in one entry keeps that entry stored instead (the writer checks the same limit), so every archive the product writes imports.

## What already exists (MG-353, MG-354, MG-1616 slice 1, MG-3850)

- A portable archive stores every entry uncompressed (stored); import refuses any compressed entry
  (`ws.archive.method`) and any entry whose declared size is out of proportion to its stored size (`ws.archive.ratio`,
  limit 100).
- The repository has no compression library, and owner decision 321 forbids adding one or downloading anything.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A musician exports a compact archive of a long history (Priority: P1)

A musician with a song of many versions wants a smaller file to send or keep. They export with the compact option; the
archive is smaller than the song's snapshot and imports on another machine with every version unchanged.

**Independent Test**: export a song with a long history both ways and compare sizes; import the compact one and compare
every version.

**Acceptance Scenarios**:

1. **Given** a song workspace with a long history (at least 200 versions on two branches), **When** it is exported with
   the compact option, **Then** the archive is smaller than the snapshot database it holds and smaller than the same
   song exported without the option.
2. **Given** that compact archive, **When** it is imported, **Then** the new workspace has the same version ids, the same
   version history (every revision's envelope and score hash, and the history digest), the same branches, blob digest
   and workspace id, and every asset has the same bytes.
3. **Given** the compact option is not chosen, **Then** the archive is byte-for-byte what it is today (stored entries).
4. **Given** the command-line export of a whole song with `--compact`, **Then** it writes the compact archive and says
   so; without the flag, nothing changes.

### User Story 2 - The inflater reads standard DEFLATE (Priority: P1)

The in-house reader must decode any valid DEFLATE stream, not only what the in-house writer makes.

**Independent Test**: decode test vectors written by hand in the test from the DEFLATE format description (RFC 1951).

**Acceptance Scenarios**:

1. **Given** a stored (uncompressed) block, a fixed-Huffman block and a dynamic-Huffman block written by hand from the
   format description, **When** they are inflated, **Then** each gives its known bytes.
2. **Given** a stream of several blocks of mixed types, with a back reference that overlaps its own output and one that
   reaches back across a block boundary, **Then** the known bytes.
3. **Given** the in-house writer's output for varied inputs (empty, one byte, repeats, random bytes, 3 MiB of text),
   **Then** inflating it gives the input back.

### User Story 3 - A corrupt stream is refused (Priority: P1)

**Acceptance Scenarios**:

1. **Given** planted corrupt streams (reserved block type, stored block whose length check fails, a distance further back
   than the output, an invalid code-length set, a stream cut short, a stream that would give more bytes than declared),
   **When** they are inflated, **Then** each is refused with a named reason and no output is kept.
2. **Given** a compact archive whose compressed entry is damaged (one byte changed), **When** it is imported, **Then**
   import refuses it (`ws.archive.crc` or `ws.archive.deflate`) and nothing is created.

### Edge Cases

- An entry that DEFLATE would not make smaller is kept stored, also in a compact archive.
- Empty entries are stored.
- The ratio check still applies to compressed entries; an entry that declares more than the ratio limit times its
  stored size is refused before extraction, and the writer never writes one (it stores such an entry).
- Inflation never writes more than the declared size; a longer stream is refused.
- A compact archive past 4 GiB uses the same large records (MG-3850).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The archive export accepts a compact option (default off). With it, each entry is compressed with the
  in-house DEFLATE writer and kept compressed only when that makes it smaller; without it, the bytes are unchanged.
- **FR-002**: The in-house inflater decodes stored, fixed-Huffman and dynamic-Huffman blocks as RFC 1951 defines them,
  bounded by the declared output size.
- **FR-003**: The inflater refuses malformed input with `ws.archive.deflate` and a reason; the entry's CRC-32 is still
  checked after inflation (`ws.archive.crc`).
- **FR-004**: Import accepts compressed (DEFLATE) entries and still refuses every other compression method, encryption
  and data descriptors; the ratio and size limits apply to compressed entries.
- **FR-005**: The whole-song export of the workspace command line gains `--compact`.
- **FR-006**: Tests: hand-written vectors (US2), planted corrupt streams (US3-AS1), a writer round trip, and a real
  long-history compact export and import (US1) with the version comparison.
- **FR-007**: No new dependency, no download; the writer and reader are part of the Qt-free core.

### Key Entities

- **Compressed entry**: an archive entry stored with the DEFLATE method: its compressed size, uncompressed size and
  CRC-32 of the uncompressed bytes.

## Success Criteria *(mandatory)*

- **SC-001**: The compact archive of a 200-version song is smaller than its snapshot database (strictly) and imports with
  100% of version hashes identical.
- **SC-002**: 3 of 3 block types and the mixed stream decode to their known bytes.
- **SC-003**: 6 of 6 planted corrupt streams and 1 damaged compact archive are refused.
- **SC-004**: Archives exported without the option are byte-identical to before; existing archive tests pass unchanged.

## Assumptions

- Compression level: one fixed in-house level (a simple hash-chain matcher with fixed-Huffman blocks) that favours
  correctness over ratio; better ratios are a later improvement.
- Encryption is excluded (owner question pending).
- Any standard ZIP tool can read a compact archive (DEFLATE is ZIP method 8).
