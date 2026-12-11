# Feature Specification: Album stage contract

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1161-mg-1161-album-stage-contract`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1161 (engineering allocation draft alloc-eng.md, research table B12, row 31; before the OPP-26 ablation;
priority P2; batch S5). Scope as drafted: a versioned, compact album-stage contract with fixtures. Acceptance as drafted:
`album.stage_contract`: schema version refusal; fixtures round-trip; a planted truncated stage is refused. Predecessor:
MG-1111 (auto album stores an `mg.album/1` album revision from its track branches). Existing: `mg.album/1` (album
layer, MG-629): a bible (motifs, harmonic signature, palette, tempo band, key set) and an ordered track list with arc
slots, one canonical byte form, limits of 16 tracks, 8 motifs, 16 palette entries and 6 keys. Research input
(research/paper, input files, not ledger edges): RP-220 handoff `specs/rp-220-album-continuity/handoff.md` and protocol
`docs/lab/research-review-audit/after-t6/rp-220-album-continuity.md`: carry the 14 planted cases of protocol §3 as
versioned fixtures (or say which cannot be expressed), and state which released command shows per-track tempo, key
signature, instrument programs, motif-finder output and track order for a realised album. RP-220 measures declared
constraints only (A1 track count and order, A2 tempo per track, A3 key per track, A4 seam relation, A5 shared motif,
A6 instrument palette, H1 hook-copy guard); no quality claims; holdout albums are never read.

## User Scenarios & Testing *(mandatory)*

The users are research (RP-220), who check each declared album constraint against what was realised, the OPP-26
ablation, which compares album stages, and engineering, which needs a stable record between the album plan and the
realised tracks.

### User Story 1 - One compact record per album stage (Priority: P1)

For an album revision, a command writes an album-stage record: the declared constraints from the album plan (track
count and order, tempo per track, key per track, seam relations, shared motif assignments, instrument palette) and the
realised facts from the tracks (track order, tempo, key signature, programs used, motif-finder result per assigned
track), with a schema version.

**Why this priority**: RP-220 and OPP-26 need one stable, versioned record instead of reading many outputs.

**Independent Test**: write the record for a fixture album, read it back; the bytes are identical (canonical form).

**Acceptance Scenarios**:

1. **Given** a fixture album revision, **When** the stage command runs, **Then** it writes a record with the schema
   version, every declared constraint and every realised fact for every track.
2. **Given** that record, **When** it is read and written again, **Then** the bytes are identical.
3. **Given** a record with an unknown schema version, **When** it is read, **Then** it is refused naming the version.
4. **Given** a planted truncated record (cut mid-way), **Then** it is refused as truncated and nothing is read from it.

---

### User Story 2 - RP-220's 14 planted cases as fixtures (Priority: P1)

The 14 planted cases (a pass and a fail case for each of A1-A6 and H1) exist as versioned fixture albums with their
expected labels, so each RP-220 measure can be checked before it is read on a real album.

**Why this priority**: RP-220 marks a measure invalid unless its planted pass gives `holds` and its planted fail gives
`violated`.

**Independent Test**: every fixture's record is written; a simple checker applying each declared constraint gives the
expected label.

**Acceptance Scenarios**:

1. **Given** FX-A1-P (four tracks in declared order) and FX-A1-F (tracks 2 and 3 swapped), **Then** their records show
   order matching and not matching respectively.
2. **Given** FX-A2-F (one track 4 bpm off), FX-A3-F (one track a whole tone up), FX-A4-F (one seam outside its tempo
   band), FX-A5-F (motif removed from one assigned track), FX-A6-F (one program outside the palette), FX-H1-F (one hook
   copied exactly into a second track), **Then** each record exposes the fact that makes the case fail, and each
   matching pass case exposes the facts that make it pass.
3. **Given** a case that cannot be expressed in the album format, **Then** it is listed with the reason instead of being
   silently dropped.

---

### User Story 3 - Named released command for realised facts (Priority: P2)

The handoff asks which released command shows the realised facts; the answer is the stage command itself, documented
with its output fields so research can cite it.

**Why this priority**: research must use released binaries only.

**Independent Test**: the command's help text lists every field; running it on a fixture album prints them.

**Acceptance Scenarios**:

1. **Given** the released binary, **When** the stage command's help is shown, **Then** it lists the record fields in
   plain words.

### Edge Cases

- A constraint the album plan does not declare: recorded as `not declared`, never as a pass (RP-220 rule).
- A track whose realisation failed: recorded with its declared constraints and `realised: missing`.
- An album at the limits (16 tracks, 8 motifs): the record stays within its size limit; beyond the limit the album is
  already refused by `mg.album/1`.
- Records of different binaries or schema versions: each record names the binary sha256 and schema version; they are
  never merged.
- Holdout albums: the command refuses paths inside the sealed holdout folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A released command MUST write an album-stage record for an album revision with: schema version, binary
  sha256, album revision id, declared constraints (track count and order, tempo per track, key per track, seam
  relations, shared motif assignments, palette) and realised facts per track (order, tempo, key signature, programs,
  motif-finder result per assigned motif, hook fingerprints for H1).
- **FR-002**: The record MUST have one canonical byte form; read-then-write MUST give identical bytes.
- **FR-003**: Reading MUST refuse an unknown schema version and a truncated or malformed record, naming the reason.
- **FR-004**: An undeclared constraint MUST be recorded as `not declared`.
- **FR-005**: The 14 RP-220 planted cases MUST exist as versioned fixtures with expected labels and sha256 values; any
  case that cannot be expressed MUST be listed with its reason.
- **FR-006**: `album.stage_contract` MUST test: round trip on every fixture, unknown-version refusal, truncated-record
  refusal and the expected fact for each planted case.
- **FR-007**: The command's help MUST list every record field in plain words.
- **FR-008**: The command MUST refuse inputs inside the sealed holdout folder.
- **FR-009**: The record and help text MUST make no quality or listening claims.

### Key Entities

- **Album-stage record**: schema version, binary sha256, album revision id, declared constraints, realised facts per
  track and seam.
- **Planted fixture**: case id, album files, expected label, sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture records round-trip byte for byte.
- **SC-002**: 14 of 14 planted cases expressed (or each missing one listed with a reason) and each exposes the expected
  fact.
- **SC-003**: 100% of planted bad records (unknown version, truncated) are refused.
- **SC-004**: Research can cite one released command for all realised facts (help lists 100% of fields).

## Assumptions

- MG-1111 has landed so an auto album has an `mg.album/1` revision to describe.
- The motif finder is the released all-voices motif finder at its shipped threshold (RP-220 A5).
- H1's hook comparison itself belongs to E32's guard; this record only carries the hook fingerprints it needs.
- The record lives beside the album revision in the workspace and in the album export bundle.
