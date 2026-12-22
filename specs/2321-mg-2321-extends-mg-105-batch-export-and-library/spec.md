# Feature Specification: Batch export keeps each take's origin and index (MG-2321, extends MG-105)

**Feature Branch**: `feat/r7-g090-export` (spec folder `specs/2321-mg-2321-extends-mg-105-batch-export-and-library`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger row MG-2321, a rule-8 addition to the passed MG-105 (Batch export and library). Source R8-048, units
CX015-0296..0298 (a draw fixture of paired takes, each pair pointing back to its origin brief and seed). Acceptance AC-1:
"keep origin identical export @ take-index [extension]", test `backlog.r8_048.ac01`, which fails when the MG-105
behaviour is reverted to its passed state. Started under owner decisions 311 and 323, group R7-G090.

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is a reversible lead decision with the conservative option.

- Q: Is the take index the item's position in the batch, or a number that changes the seed of each take? → A: The position (0-based). The seed is never changed, so the export stays identical to its origin (FR-001, FR-003).
- Q: Does this item add a window, panel or command to show the take index? → A: No. It is recorded in the batch result and the library tags, which the existing library search already filters; no new UI or CLI contract.
- Q: Is a take whose library row could not be written still reported with its index and origin? → A: Yes, every outcome carries them, whatever its error (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every exported take says where it came from and where it stood in the batch (Priority: P1)

A person queues several candidates (takes) for batch export into the library. The batch runs several exports at once,
renames folders whose names collide and may be cancelled part-way. Afterwards every result, and every library entry the
batch made, names the take's index (its 0-based position in the queued batch) and its origin (the name and seed it was
queued with), so each output maps back to the take it came from regardless of finishing order, folder renames or
cancellation.

**Why this priority**: it is the "@ take-index" half of AC-1: a draw of paired takes is useless when outputs cannot be
traced back to their origin.

**Independent Test**: queue six takes (two with the same name, one unsafe name) and export them with three at once;
outcome i has take index i and the origin name and seed of item i; the library entry of each outcome carries the tags
`take:<i>` and `origin:<name>`; a library search by tag `take:3` finds exactly item 3.

**Acceptance Scenarios**:

1. **Given** a batch of six takes exported with three in parallel, **When** it finishes, **Then** outcome i reports take
   index i, origin name equal to item i's name and origin seed equal to item i's seed, for every i.
2. **Given** two takes named "song 0", **When** both are exported, **Then** their folders differ ("song 0" and
   "song 0-2") and their take indexes and library tags still tell them apart.
3. **Given** a cancelled batch, **When** it returns, **Then** each outcome still names its take index and origin, and
   none is marked done.

---

### User Story 2 - A batch export is identical to exporting the origin alone (Priority: P1)

The MIDI file a batch export writes for a take is byte-for-byte the file a single export of the same request writes, so
the batch adds bookkeeping only and never changes the music.

**Why this priority**: the "keep origin identical export" half of AC-1, and the owner's rule that export bytes stay
unchanged.

**Independent Test**: export each take of the batch again on its own; the full-song MIDI file of each batch folder has
the same SHA-256 as the single export.

**Acceptance Scenarios**:

1. **Given** a batch take and a single export of the same request with the same options, **When** both full-song MIDI
   files are compared, **Then** their bytes are equal.

### Edge Cases

- A take name with a comma: the origin tag replaces each comma with `_` (library tags may not contain commas); the
  outcome keeps the name exactly.
- A take refused for an unsafe name (path traversal): its outcome still names its take index and origin and has no
  library entry, as before.
- An empty batch: no outcomes, no library entries, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every batch outcome MUST carry the take index (0-based position of its item in the queued batch), the
  origin name (the item's name as queued) and the origin seed (the item's request seed), also for refused and cancelled
  items.
- **FR-002**: Every library entry made by a batch MUST carry the tags `take:<index>` and `origin:<name>` (commas in the
  name replaced by `_`), searchable by the existing tag filter.
- **FR-003**: The full-song MIDI file written for each take MUST be byte-identical to a single export of the same
  request and options.
- **FR-004**: Folder naming, duplicate resolution, traversal refusal, cancellation and crash recovery MUST behave as in
  MG-105; the library schema version stays 2.
- **FR-005**: The check `backlog.r8_048.ac01` MUST fail when the take index or origin is not recorded (the MG-105
  behaviour), and pass with this feature.

### Key Entities

- **Take**: one queued batch item: name, compose request (with seed), position in the batch.
- **Batch outcome**: per take: ok, error, library id, folder, take index, origin name, origin seed.
- **Library entry**: the existing row; its tags gain `take:<n>` and `origin:<name>`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 outcomes of the test batch map back to their item by take index and origin (0 mismatches).
- **SC-002**: Every successful take's full-song MIDI equals its single export byte for byte (0 differences).
- **SC-003**: A tag search for one take index returns exactly one entry.
- **SC-004**: The existing MG-105 batch test passes unchanged.

## Assumptions

- "Take index" is the item's position in the queued batch; the ledger gives no other definition, and the source draw
  fixture identifies each take by its position and origin (brief and seed).
- "Origin" is the take's queued name and seed; the request itself is already recorded in each bundle's manifest.
- No seed is changed per take: changing the seed would break "origin identical".
- The library is the Qt part of the product (MG-105); nothing moves into the Qt-free core.
