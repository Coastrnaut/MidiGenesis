# Feature Specification: Album, export, analyze and metrics contracts on workspace revisions (MG-2664, extends MG-691)

**Feature Branch**: `feat/r7-g145-album` (group R7-G145; no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2664 (extends passed MG-691, rule-8 residual): prove exact metric ids from analyze --all, audio confinement of export, key-flow and energy-order values of album check, and read-only exports, with planted faults."

## Context

MG-691 (passed) added `studio album create|add-track|order|check|export`, `studio export`, `studio analyze [--all]` and
`studio metrics` on workspace revisions. Its tests prove counts and presence. The full review of R8-391 left these asks:
AC-1 every registered metric is reachable through analyze (covered by MG-691, `cli.r6_studio_analyze`); AC-2 the exact
registry ids, not only their count; AC-3 audio is produced only by the offline sound render; AC-4 the key-flow and
energy-order values of album check are asserted; AC-5 export leaves the workspace unchanged. This feature proves AC-2..5
with one contract test over the real studio binary, changing no stored song, export or default.

## Clarifications

### Session 2026-12-22

- Q: Which songs and keys make the key-flow fixture album? → A: Frozen plan item 004 songs main-01 (C major), main-02 (D major) and main-05 (A minor, relative major C); the test reads each song's KEY line, maps it to the circle-of-fifths position of its relative major and expects key flow 4 for order t1, t2, t3 and 2 for t2, t1, t3.
- Q: What counts as "energy order values" being asserted? → A: Each track row gives position 1..N in album order and an energy in 0..1, and a track keeps the same energy when the album is reordered (energy belongs to the song, position to the order).
- Q: Which workspace state proves export is read-only? → A: The head revision and branch list (`midigenesis_ws log`/branch listing through the studio) and the album head token from `studio album check`; all equal before and after the eight export runs.
- Q: How is the package's offline preview proved? → A: The package folder holds `preview.wav` and no SoundFont record file beside it, and the command uses no provider (the CLI never loads a SoundFont backend).
- Q: Does this feature change product code? → A: No. It is a contract test over the existing commands; if a check fails, the fix becomes part of this feature only when it is the smallest change that meets MG-691's own contract, otherwise it is reported.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every metric by its exact name (Priority: P1)

A person who scripts the studio runs `studio analyze --all` and gets exactly the metrics of the published metric
catalogue, by id, once each and in catalogue order, so a script that asks for a metric by name never finds it missing.

**Why this priority**: a count can match while one id is renamed or swapped; scripts address metrics by id.

**Independent Test**: compare the ids of `analyze --all` with the ids of the generated metric catalogue one by one.

**Acceptance Scenarios**:

1. **Given** a project revision, **When** the person runs `studio analyze --all --json`, **Then** the listed ids equal
   the catalogue ids in the same order, each once.
2. **Given** a planted list with one id dropped or renamed, **When** the comparison runs, **Then** it is rejected and
   names the id.

---

### User Story 2 - Sound only from the offline render (Priority: P1)

A person exporting a song gets sound only from the built-in offline render (`--format wav`, and the preview inside a
package), and any other audio format is refused before anything is written.

**Why this priority**: the product promises offline work and no hidden sound path.

**Independent Test**: `studio export --format mp3|flac|ogg|aiff` exits 2 with `studio.usage.params` (message naming `params/format`) and leaves the out
folder empty; `--format wav` reports how the sound was made with the built-in instruments.

**Acceptance Scenarios**:

1. **Given** a project, **When** the person runs `studio export --format mp3 --out DIR`, **Then** the exit code is 2, the
   error code is `studio.usage.params` (message naming `params/format`) and DIR holds no file; the same for flac, ogg and aiff.
2. **Given** a project, **When** the person runs `studio export --format wav --out DIR`, **Then** the result and the
   manifest carry a `render` record naming the built-in instrument set, and `song.wav` exists.
3. **Given** a project, **When** the person runs `studio export --format package --out DIR`, **Then** the package's
   preview audio record names the built-in (oscillator) render and no SoundFont record is written.

---

### User Story 3 - Key flow and energy order I can check by hand (Priority: P2)

A person checks an album whose track keys and energies are known and sees the key-flow total equal to the sum of the
key distances between neighbouring tracks, and each track's position and energy; after reordering, the key flow is the
total of the new order.

**Why this priority**: the order advice is only trustworthy when its numbers are right, not just present.

**Independent Test**: album of main-01, main-02 and main-05 with stated keys; expected key flow (4, then 2 after
reordering) computed in the test from the stated keys by the documented distance rule.

**Acceptance Scenarios**:

1. **Given** an album of songs with known keys, **When** the person runs `studio album check`, **Then** `key_flow` equals
   the independently computed sum and each track row has its position (1..N) and energy.
2. **Given** an album of the same songs added in the order t2, t1, t3 (`studio album order` only proposes an order by
   its arc template, so the person's own order is made by adding the tracks in that order), **When** check runs,
   **Then** `key_flow` equals the independently computed sum of that order.
3. **Given** a planted report with key_flow off by one, **When** the comparison runs, **Then** it is rejected.

---

### User Story 4 - Export changes nothing (Priority: P2)

A person exports any format, or the album, and the workspace is exactly as before: same head revision, same branches,
same album head.

**Why this priority**: export is a read action; a silent new revision would break replay and undo.

**Independent Test**: record the head revision, branch list and album head; run every export format and album export;
compare.

**Acceptance Scenarios**:

1. **Given** a project with an album, **When** the person runs `studio export` for mid, musicxml, mgproj, archive,
   package, production and wav and `studio album export`, **Then** head revision, branch list and album head are
   unchanged.
2. **Given** a planted head token that changed, **When** the comparison runs, **Then** it is rejected.

### Edge Cases

- A metric whose value is unknown is still listed by id (value null), never left out.
- A track whose key cannot be read adds no distance (as the arc check defines); the fixture uses readable keys only.
- An export refused for its format writes no manifest either.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The proof of AC-1 MUST name the passed MG-691 test `cli.r6_studio_analyze` (every registered metric listed).
- **FR-002**: The contract test MUST compare the ids of `studio analyze --all` with the ids of the generated metric
  catalogue (`tests/resources/generated/reference/metrics/metric-catalog.md`) id by id and in order, each once.
- **FR-003**: `studio export` MUST refuse mp3, flac, ogg and aiff with `studio.usage.params` (message naming `params/format`), exit 2 and no file written.
- **FR-004**: The wav export MUST report its `render` record (built-in instrument set) in result and manifest; the package
  preview audio MUST come from the built-in render with no SoundFont record when no SoundFont backend is chosen.
- **FR-005**: The contract test MUST compute the expected key flow from the songs' stated keys with the documented
  key-flow distance and compare it with `studio album check` for two orders; each track row MUST give position 1..N and
  energy in 0..1, the same energy for the same track in both orders.
- **FR-006**: After every `studio export` format and `studio album export`, the head revision, branch list and album
  head MUST be unchanged.
- **FR-007**: Each comparison MUST reject its planted fault: an id dropped, key_flow off by one, a changed head token.
- **FR-008**: No product behaviour, stored song, export byte or default changes; no metric registry row; no provider
  call; album check stays advice and never reorders songs.

### Key Entities

- **Catalogue id list**: the metric ids in the generated catalogue, in registry order.
- **Key-flow expectation**: the sum over neighbouring tracks of the key distance between their stated keys.
- **Workspace state record**: head revision, branch ids and album head token.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of catalogue ids appear in `analyze --all`, in the same order, with no extra id.
- **SC-002**: 4 of 4 non-offline audio formats are refused with no file written.
- **SC-003**: Key flow matches the hand-computed value for 2 of 2 album orders.
- **SC-004**: 8 of 8 export runs leave the workspace state record unchanged.
- **SC-005**: 3 of 3 planted faults are rejected.

## Assumptions

- The key-flow distance is the one the arc check documents (album key text parsed into tonic and mode); the test
  restates it from the MG-691/MG-662 contract and computes it from the stated keys, not from the report.
- The generated metric catalogue is kept fresh against the registry by its own check (`core.metric_baseline`), so it
  is a trustworthy independent list of the registry ids.
- Test: `cli.album_export_contracts` (real `midigenesis_ws`, offline, 0 USD).
