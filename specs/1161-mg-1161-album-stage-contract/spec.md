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

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Which released command writes the record and shows the realised facts? → A: A new `stage` subcommand in the
  existing `studio album` command group (beside arc, motifs, relations, sequence, duplicates and export), taking a
  project and an album revision and writing one record file. This is the command named to research for per-track
  tempo, key signature, programs, motif-finder output and track order.
- Q: What is the record's schema id and how are versions handled? → A: `mg.album.stage/1`. Reading accepts only that
  exact id; any other id is refused with `album_stage.unknown_version` naming it. A later layout gets a new id and a
  migration test; old records are never rewritten.
- Q: How is a truncated or damaged record recognised? → A: The record ends with the sha256 of its canonical body. A
  record that does not parse, lacks a required field, or whose stored sha256 differs from the body is refused with
  `album_stage.truncated` (parse or missing field) or `album_stage.digest_mismatch`; no partial content is returned.
- Q: Can all 14 RP-220 cases be expressed in the album format, and how is A4 (seam tempo) declared? → A: All 14 are
  expressible. `mg.album/1` declares per-track planned tempo and key and the album tempo band, but no separate seam
  rule, so A4 uses the album tempo band for both sides of each seam (last tempo of track n and first tempo of track
  n+1). The record states this rule beside the A4 facts, and research may label A4 as "seam judged by album band".
- Q: Where do the fixtures live and what do they contain? → A: In one fixtures folder for this feature in the tests
  tree, one subfolder per case (FX-A1-P … FX-H1-F) with the `mg.album/1` file, one small MGL file per track and an
  `expected.json` (case id, measure, expected label, fact that decides it), plus one index file listing every case's
  sha256. All text, no audio, no holdout material; fixture changes need a new index version.
- Q: How does A4 judge the key part of a seam, and is the album-band tempo rule confirmed? → A: Research confirmed
  (RP-220 protocol, rp-220-album-continuity.md L39: A4 is "within the declared band; exact relation where no band is
  declared"; L29: only "declared constraint X held / was violated" claims are allowed). Tempo: the album tempo band is
  the declared band for every seam; each seam's end and start tempo are judged against it. Key relation: if
  `mg.album/1` declares an album key or key relation, each seam is judged against it exactly; if it declares none,
  the key part is recorded as `undeclared`, neither a pass nor a violation. A planted key-relation fail case, to be
  added by RP-220's deviation note, is a pending task.

### Session 2026-12-20

Autonomous run (lead brief for this batch): reversible defaults, not owner approvals.

- Q: How much of this feature is built under MG-1161? → A: The record contract itself: the record, its reading and
  writing, its refusals, "one bible, per-song receipts" and the fixture round trip. The command, the 14 planted cases,
  the hook fingerprints, the holdout path rule and the judged key relation are a proposed split (see Scope split),
  because together they are over three hours of work. The parts below marked (split) are not claimed by MG-1161.
- Q: What does "one bible, per-song receipts" mean in the record? → A: The record holds the album's bible once. Each
  song has a receipt: its declared values, its realised facts, and the sha256 of the bible it was made under.
- Q: Which bible errors are refused? → A: No bible: `album_stage.missing_bible`. Two bibles, written twice in the record
  or a second one inside a receipt: `album_stage.duplicate_bible`. A receipt that names another bible:
  `album_stage.other_bible`.
- Q: What about a record with extra or reordered text? → A: Only the one canonical form is read; anything else is
  refused with `album_stage.not_canonical`.
- Q: How is a motif result recorded? → A: The names of the bible motifs found in the song by the existing album motif
  search, in bible order.

## User Scenarios & Testing *(mandatory)*

The users are research (RP-220), who check each declared album constraint against what was realised, the OPP-26
ablation, which compares album stages, and engineering, which needs a stable record between the album plan and the
realised tracks.

### User Story 1 - One compact record per album stage (Priority: P1)

For an album revision, the product builds an album-stage record: the declared constraints from the album plan (track
count and order, tempo per track, key per track, seam relations, shared motif assignments, instrument palette) and the
realised facts from the tracks (track order, tempo, key signature, programs used, motif-finder result per assigned
track), with a schema version.

**Why this priority**: RP-220 and OPP-26 need one stable, versioned record instead of reading many outputs.

**Independent Test**: write the record for a fixture album, read it back; the bytes are identical (canonical form).

**Acceptance Scenarios**:

1. **Given** a fixture album revision, **When** its record is built, **Then** it has the schema
   version, every declared constraint and every realised fact for every track.
2. **Given** that record, **When** it is read and written again, **Then** the bytes are identical.
3. **Given** a record with an unknown schema version, **When** it is read, **Then** it is refused naming the version.
4. **Given** a planted truncated record (cut mid-way), **Then** it is refused as truncated and nothing is read from it.
5. **Given** a record without a bible, with two bibles, or with a receipt that names another bible, **When** it is read,
   **Then** each is refused with its own reason.

---

### User Story 2 (split) - RP-220's 14 planted cases as fixtures (Priority: P1)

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

### User Story 3 (split) - Named released command for realised facts (Priority: P2)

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
- Holdout albums (split): the command refuses paths inside the sealed holdout folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST build an album-stage record for an album revision with: schema version, binary
  sha256, album revision id, declared constraints (track count and order, tempo per track, key per track, seam
  relations, shared motif assignments, palette) and realised facts per track (order, tempo, key signature, programs,
  the bible motifs found). Hook fingerprints for H1 are in the split.
- **FR-002**: The record MUST have one canonical byte form; read-then-write MUST give identical bytes.
- **FR-003**: Reading MUST refuse an unknown schema version and a truncated or malformed record, naming the reason.
- **FR-004**: An undeclared constraint MUST be recorded as `not declared`.
- **FR-005** (split): The 14 RP-220 planted cases MUST exist as versioned fixtures with expected labels and sha256 values; any
  case that cannot be expressed MUST be listed with its reason.
- **FR-006**: `album.stage_contract` MUST test: round trip on the fixture, unknown-version refusal, truncated-record
  refusal and the bible refusals of FR-017. The expected fact for each planted case is in the split.
- **FR-007** (split): The command's help MUST list every record field in plain words.
- **FR-008** (split): The command MUST refuse inputs inside the sealed holdout folder.
- **FR-009**: The record MUST make no quality or listening claims.

- **FR-010** (split): The command MUST be a `stage` subcommand of the existing `studio album` command group, writing one
  `mg.album.stage/1` record for a given project and album revision.
- **FR-011**: Reading MUST accept only `mg.album.stage/1` and refuse any other id with `album_stage.unknown_version`;
  a new layout MUST use a new id with a migration test.
- **FR-012**: The record MUST end with the sha256 of its canonical body; parse failure or a missing required field
  MUST be refused with `album_stage.truncated`, a differing sha256 with `album_stage.digest_mismatch`, returning no
  partial content.
- **FR-013**: A4 MUST judge each seam's tempo against the album tempo band (end tempo of one track, start tempo of the
  next) and the record MUST state that rule beside the A4 facts.
- **FR-015**: A4's key part MUST be recorded as `undeclared` when the album declares no key relation for the seam,
  neither a pass nor a violation; a declared relation is recorded by its name. Judging it is in the split.
- **FR-017**: The record MUST hold exactly one bible, and every song receipt MUST name that bible by its sha256; a
  missing, doubled or other bible MUST be refused with `album_stage.missing_bible`, `album_stage.duplicate_bible` or
  `album_stage.other_bible`.
- **FR-018**: A record that is not in the canonical form MUST be refused with `album_stage.not_canonical`.
- **FR-016** (split, pending): a planted key-relation fail case (from RP-220's deviation note, not yet issued) MUST be added
  to the fixtures and to `album.stage_contract` once the note names it; until then it is listed as a pending task.
- **FR-014** (split): Fixtures MUST be text only (album file, one MGL file per track, `expected.json` per case) in one folder
  per case with a versioned sha256 index; a changed fixture MUST bump the index version.

### Key Entities

- **Album-stage record**: schema version, binary sha256, album revision id, declared constraints, realised facts per
  track and seam.
- **Planted fixture**: case id, album files, expected label, sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture records round-trip byte for byte.
- **SC-002** (split): 14 of 14 planted cases expressed (or each missing one listed with a reason) and each exposes the expected
  fact.
- **SC-003**: 100% of planted bad records (unknown version, truncated, changed, no bible, two bibles, other bible) are
  refused.
- **SC-004** (split): Research can cite one released command for all realised facts (help lists 100% of fields).

## Assumptions

- MG-1111 has landed so an auto album has an `mg.album/1` revision to describe.
- The motif finder is the released all-voices motif finder at its shipped threshold (RP-220 A5).
- H1's hook comparison itself belongs to E32's guard; this record only carries the hook fingerprints it needs.
- The record lives beside the album revision in the workspace and in the album export bundle.

## Scope split (proposed to the lead; ids are allocated by the lead)

1. "Album stage command": `studio album stage` writes one `mg.album.stage/1` record for a project and album revision.
   Acceptance: help lists every field; a run on a fixture album round-trips; an input inside the sealed holdout folder
   is refused (FR-007, FR-008, FR-010, US3). Test `backlog.mg_<id>.ac01_album_stage_command`.
2. "Album stage planted cases": the 14 RP-220 cases as text fixtures with a versioned sha256 index, the hook
   fingerprints and the judged key relation. Acceptance: each case exposes its expected fact; a changed fixture without a
   new index version is refused (FR-005, FR-014, FR-016, US2). Test `backlog.mg_<id>.ac01_album_stage_planted_cases`.
