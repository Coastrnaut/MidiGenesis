# Feature Specification: Album layer

**Feature Branch**: `feat/mg-629-album-layer` (spec directory `specs/629-mg-629-album-layer`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-629 Album layer: Add an album object with a bible (motifs, harmonic signature, palette,
tempo band, key set) and a track list with arc slots, sequencing by an arc template with key flow as a soft tie-break,
stored in the durable workspace and exported as a folder of .mid/.mgl files with a manifest (research EP-8).
Acceptance: A 4-track fixture album round-trips, sequences deterministically by the arc template, the arc check reports
the template match with energy defined as bar-weighted plan ENERGY plus notes per second and mean velocity with a
margin, and it exports a manifest; every edit goes through the workspace service."

## Context and evidence

- Research proposal EP-8 (`docs/lab/engineering-plan.md`): an album object (bible: motifs, harmonic signature,
  palette, tempo band, key set) and a track list with arc slots; sequencing by an arc template (strong opener, energy
  alternation, mid-album tempo peak, calmer closer) with key flow only as a soft tie-break; export as a folder of
  .mid/.mgl plus a manifest.
- Production strategy section 4 (`docs/lab/production-strategy.md`): album bible 4.1, track list and arc 4.2, album
  checks 4.4 (curve matches the arc template; neighbours do not share key and tempo and form).
- Pilot P0 (`docs/lab/ep-pilot/REPORT.md`, section 5 item 5): "energy" was undefined and the rules "opener has the most
  energy" and "tempo peaks mid-album" conflict: the 124 BPM middle track had to be thinned and the final density margin
  was 22.4 vs 22.6 notes per second. P0 measured bar-weighted plan ENERGY, notes per second and mean velocity. "Mid-album"
  was ambiguous for 4 tracks.
- `docs/lab/pipeline-map.md`: no album concept exists in the product today.
- Song-craft register (`docs/round5/research/song-craft-register.md`, MG-629 row): S1111 (albums open strong and
  alternate energy), S1112 (tempo in an inverted U, the opener is the most agreed position, no key pattern), S1113.
- Predecessor MG-628 is not yet recorded; this feature does not depend on its files (divergence note: built before
  the predecessor is recorded, on disjoint files).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented, reversible defaults (Round 5 agent rules: no owner questions for routine choices).

- Q: Who may change the album record? → A: The person (command line and studio hosts) and the system only; an assistant
  caller may read the album, sequence preview and arc report but every album change from it is refused
  (`ws.album.not_permitted`). Assistant album proposals are a later feature.
- Q: What does "tempo peaks mid-album" mean for an even track count? → A: Any interior position (not first, not last);
  the highest interior tempo must be strictly greater than both the opener's and the closer's tempo. Fewer than 3
  tracks: not applicable.
- Q: How does the energy margin apply? → A: An absolute margin (default 0.05, allowed 0..0.25) on the combined energy,
  used only by "opener strongest" (opener >= every other track minus margin) and "closer not the weakest" (closer >=
  weakest interior track minus margin). Alternation uses the raw sign of neighbour differences; an equal neighbour pair
  fails alternation. "Closer calmer than opener" is strict (closer < opener).
- Q: Does sequencing change the album by itself? → A: No. Sequencing is a preview; the person applies it explicitly,
  which commits a new album revision against a named base revision (stale check applies).
- Q: What is exported for a track whose song version has no MGL plan at all? → A: Export is refused naming the track
  (`ws.album.export_plan`); nothing is written. Files are named `NN-<slug>.mid` and `NN-<slug>.mgl` (NN = 2-digit
  position, slug = lowercase ASCII letters/digits/hyphens of the title, else the track id) plus `manifest.json`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep an album with its bible and track list in the song workspace (Priority: P1)

A person (or the AI flow on their behalf, through the person's commands) defines an album: title, concept, the bible
(2-3 album motifs, a harmonic signature, an instrument palette, a tempo band and a key set) and a list of tracks, each
with a planned key, tempo, energy and arc slot and, once produced, the song version that holds its music. The album is
saved durably with the song workspace, every change is a new album revision, and a change prepared against an older
revision is refused.

**Why this priority**: Without a durable, validated album record nothing else (sequencing, checks, export, the later
cross-track metrics of MG-630) has anything to work on.

**Independent Test**: Create a workspace, save a 4-track fixture album, close and reopen the workspace, read the album
back and compare its canonical form byte for byte; submit a change against the old revision and see it refused with
nothing stored.

**Acceptance Scenarios**:

1. **Given** an empty workspace, **When** the person saves the 4-track fixture album, **Then** album revision 1 is
   stored and reading it back gives the same canonical bytes and content hash.
2. **Given** a workspace with album revision 2, **When** a change names revision 1 as its base, **Then** it is refused
   as stale and the album stays at revision 2.
3. **Given** an album document with a structural error (unknown field, duplicate track id, tempo band min above max,
   unknown key, more than the track limit), **When** it is saved, **Then** it is refused with a specific error code and
   nothing is stored.
4. **Given** a read-only workspace or an assistant caller, **When** an album change is submitted, **Then** it is
   refused and nothing is stored.
5. **Given** a track MGL plan, **When** the person adds it to the album, **Then** the song version of the track and the
   album revision that references it are stored in one transaction (both or neither).

### User Story 2 - Sequence the tracks by the arc template (Priority: P1)

The person asks for the track order. The system orders the tracks by the arc template: the opener has the most energy
(within a margin), energy alternates between neighbours, tempo peaks inside the album (not at either end), the closer
is calmer than the opener but not the weakest track, and no two neighbours share key, tempo and form. Key flow (closest
key signatures between neighbours) only breaks ties between orders that satisfy the template equally well. The result
is deterministic and is a preview that changes nothing; only when the person applies it is it saved as a new album
revision with each track's arc slot.

**Why this priority**: Sequencing is the album-level decision the research found most structured and checkable.

**Independent Test**: Sequence the 4-track fixture from every starting order: always the same order, and its arc check
passes.

**Acceptance Scenarios**:

1. **Given** the 4-track fixture in any input order, **When** it is sequenced, **Then** the same order results every
   time, the arc check of that order passes every rule and the album revision is unchanged (preview only).
2. **Given** two orders that satisfy the template equally, **When** sequencing, **Then** the order with the smaller key
   flow distance wins; equal key flow falls back to the input order.
3. **Given** a sequence result, **When** it is applied, **Then** it is a new album revision (through the same stale
   check) with arc slots opener, down, up, ..., closer by position.

### User Story 3 - Check the arc with a defined energy (Priority: P1)

The person asks whether the current order matches the arc template. The report lists, per track, the bar-weighted plan
ENERGY, notes per second, mean velocity, the combined energy and tempo, and per rule pass or fail with the numbers that
decided it. Energy is the combined value of the three readings; "most energy" and "closer not the weakest" accept a
stated margin, so a tempo-peak track that is slightly denser than the opener does not fail the opener rule.

**Why this priority**: P0 showed that without a defined energy and a margin two template rules conflict.

**Independent Test**: The P0 readings (plan energy 0.82/0.47/0.78/0.52, density 22.6/12.9/22.4/11.2) pass; a variant
where the middle track is denser than the opener by less than the margin still passes the opener rule; a variant
beyond the margin fails it, with the deciding numbers reported.

**Acceptance Scenarios**:

1. **Given** the fixture album in its sequenced order, **When** checked, **Then** every rule passes and the report
   names the template, the margin and every reading.
2. **Given** a track without a produced song version, **When** checked, **Then** its readings come from its planned
   energy only and the report marks it "planned" rather than "measured".

### User Story 4 - Export the album folder with a manifest (Priority: P2)

The person exports the album to a folder they choose. The folder receives, per track in album order, a .mid file and
an .mgl file named by position and title, and a manifest describing the album (title, bible, track order, arc slots,
readings, arc check result, file names and their SHA-256). Export never runs automatically and never writes inside the
workspace directory; an existing folder is refused unless the person allows overwriting.

**Why this priority**: Export is how the album leaves the studio, but it depends on stories 1-3.

**Independent Test**: Export the fixture album; the manifest lists 4 tracks in order, each .mid reads back with the same
note count as the stored song version, each .mgl parses, and the file hashes match the manifest.

**Acceptance Scenarios**:

1. **Given** the sequenced fixture album, **When** exported to a new folder, **Then** the folder holds 4 .mid, 4 .mgl
   and manifest.json and nothing else.
2. **Given** a track without a song version, **When** exporting, **Then** export is refused naming that track and no
   file is written.
3. **Given** the target folder exists, **When** exporting without overwrite, **Then** it is refused and nothing is
   written.

### Edge Cases

- Empty, one-track and two-track albums: each rule reports "not applicable" instead of failing when the album has
  fewer tracks than the rule needs (see the applicability list in FR-008).
- More tracks than exhaustive search allows: a deterministic local search is used and the report says so.
- Ties in maximum tempo between an end track and an interior track: the tempo-peak rule fails (the peak must be inside).
- A track's song version has no attached plan (manual edits detached it): its plan energy comes from the detached plan
  reference if present; with no plan at all the plan reading is absent and the combined energy is the mean of the
  remaining measured readings (notes per second and mean velocity); the track is still reported "measured".
- A track references a branch that does not exist: the album change is refused.
- Track tempo outside the bible's tempo band or key outside the key set: reported as album check findings, not schema
  errors.
- Album text fields with control characters, oversized documents or non-UTF-8 text: refused.
- A stored album revision that fails verification (missing number, broken base chain, hash or canonical bytes that do
  not match): reading the album fails with `ws.album.corrupt`; nothing is repaired or rewritten automatically.
- Add-track creates the track's alternative branch first (a branch record only); if the following song commit with
  the album revision fails, the empty branch remains visible as an unused alternative but no song version and no album
  revision are stored.
- Export failure part-way (disk full): files go to a temporary sibling folder that is removed on failure; the target
  folder never holds a partial album.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST represent an album with: a title, an optional concept, a bible (0-8 named motifs written
  as MGL motif bodies, a harmonic signature of roman numerals, an instrument palette of up to 16 named parts with General
  MIDI programs, a tempo band, and a key set of 1-6 keys), an arc template id, an energy margin, and an ordered list of
  0-16 tracks (an album may start empty and gain tracks one by one).
- **FR-002**: Each track MUST have a stable id, a title, a planned key, tempo and energy, an arc slot, and optionally the
  song branch that holds its music.
- **FR-003**: The album MUST have a strict, versioned schema and one canonical byte form; reading and writing the same
  album gives the same bytes and content hash.
- **FR-004**: Every album change MUST go through the workspace service: it names the album revision it was prepared
  against (none for the first revision); inside one write transaction a different current revision is refused as stale
  (`ws.album.stale`); a read-only workspace and any assistant caller are refused (`ws.album.not_permitted`); a refused
  or failed change stores nothing.
- **FR-005**: Adding a track from an MGL plan MUST store the track's song version and the album revision that
  references it in one transaction.
- **FR-006**: The album history MUST list every revision with author, reason and content hash.
- **FR-007**: The system MUST compute per-track readings: bar-weighted plan ENERGY (sections without ENERGY count 0.5;
  sections with no bars are skipped; a plan with no bars gives no reading), notes per second over the song length (all
  notes of all tracks, drums included), mean velocity, and a combined energy = mean of plan energy, notes per second
  divided by 32 (capped at 1) and mean velocity divided by 127. A reading that cannot be taken (no plan, no notes or a
  zero-length song) is left out and the mean is taken over the readings that exist; if none exists, the combined
  energy is the track's planned energy. A track without a song version is reported "planned" and its combined energy
  is its planned energy; a track with a song version is reported "measured".
- **FR-008**: The arc check MUST evaluate the template rules (opener strongest within margin, energy alternation,
  interior tempo peak, closer calmer than the opener, closer not weaker than the weakest interior track by more than the
  margin, neighbours not sharing key and tempo and form, tempo in band, key in key set) and report each rule with its
  deciding values. Applicability by track count (a rule below its minimum reports "not applicable", never a failure):
  opener strongest, closer calmer and neighbours distinct need 2 or more tracks; energy alternation, interior tempo
  peak and closer not weakest need 3 or more; tempo in band and key in key set apply from 1 track. An empty album
  reports every rule not applicable. Tempo-in-band and key-in-set failures count as findings (not order dependent);
  the other rules count as template violations.
- **FR-009**: Sequencing MUST choose the order with the fewest template violations, then the smallest key flow
  distance, then the earliest input order; it MUST be deterministic and MUST be exhaustive for up to 8 tracks.
- **FR-010**: Sequencing MUST be a preview that changes nothing; applying it is an explicit person action that MUST
  store a new album revision (stale check against the named base) with arc slots assigned by position.
- **FR-011**: Export MUST write, only on the person's request and only to the folder they name, one .mid and one .mgl
  per track and a manifest with album, bible, order, slots, readings, check result and per-file SHA-256; it MUST refuse
  an existing folder without overwrite, a folder inside the workspace, any track without a song version and any track
  whose song version has no plan (`ws.album.export_plan`); a refused export writes no file.
- **FR-012**: The command line MUST offer album show, set, add-track, sequence, check, export and history commands with
  JSON output.
- **FR-013**: Existing song workspace behaviour, fixtures and commands MUST stay unchanged. Album changes MUST never
  modify an existing song version, lock or branch: album set and sequence apply write only album revisions; add-track
  only creates the track's own alternative branch `album-<id>` from the head of main (or reuses that branch when an
  earlier failed attempt left it unreferenced) and appends a new song version to it through the normal song commit
  with its lock and stale checks; main and every other branch, their versions and the locks stay as they were.

### Non-functional Requirements

- **NFR-001**: Model, readings, sequencing, check and persistence belong to the Qt-free core; no network anywhere.
- **NFR-002**: Album records contain no credentials, prompts, transcripts or personal paths.
- **NFR-003**: Sequencing of 8 tracks completes in under one second on the development machine.
- **NFR-004**: Album text output is plain text and JSON (accessible to screen readers and scripts); no studio UI is
  required.

### Non-goals

- Several albums per workspace, album-level undo UI, studio album panel.
- Cross-track motif recurrence metrics and curves (MG-630).
- Generating tracks or calling Claude or Qwen.
- Rendering audio.

### Key Entities

- **Album**: title, concept, bible, arc template, margin, ordered tracks; one per workspace; revisioned.
- **Album bible**: motifs, harmonic signature, palette, tempo band, key set.
- **Album track**: id, title, planned key/tempo/energy, arc slot, optional song branch.
- **Album revision**: number, base, author, reason, content hash, time.
- **Track readings**: plan energy, notes per second, mean velocity, combined energy, tempo, key, form, source.
- **Arc report**: template, margin, per-rule results, overall pass.
- **Export manifest**: album, order, files with hashes, readings, check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The 4-track fixture album round-trips through save, close, reopen and read with identical canonical bytes.
- **SC-002**: Sequencing the 4-track fixture from all 24 starting orders gives one and the same order.
- **SC-003**: The arc check of the sequenced fixture passes every applicable rule and reports all three readings and
  the margin for every track.
- **SC-004**: 100% of stale, read-only, assistant and invalid album changes are refused with nothing stored.
- **SC-005**: The exported folder holds exactly one .mid and one .mgl per track plus the manifest, and every manifest
  hash matches its file.

## Assumptions

- One album per song workspace; its tracks are branches of that workspace.
- Default arc template `classic-v1`, default margin 0.05 on the combined energy (documented default, reversible).
- Notes per second counts every note of every track, drums included, as in P0.
- The album record is kept inside the existing song workspace, append-only (every change adds a revision), with no change
  to the workspace format that would need a migration.
