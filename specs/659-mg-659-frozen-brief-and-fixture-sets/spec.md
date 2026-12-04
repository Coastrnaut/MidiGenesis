# Feature Specification: Frozen brief and fixture sets

**Feature Branch**: `feat/mg-659-frozen-briefs`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-659 (R6-004) Frozen brief and fixture sets. Why: theme T1 (Experiment harness and evidence flow); enables the experiments of theme T1. Who: the engineering lead, feature agents and the research lead. Behaviour: experiments share one frozen, provenance-recorded input set. Acceptance: manifest hashes match; the manifest lists the R6-245 sealed.sha256 file by hash and no sealed holdout file is in the repository; every brief states tempo, metre, key, length and section targets as checkable fields alongside its prose, in a sidecar valid against the R6-245 schema tests/fixtures/r6/brief-targets.schema.json; no fixture is derived from a copyrighted song. Failure that must be detectable: a fixture changes after any registered run without a deviation entry."

## Clarifications

### Session 2026-12-04

- Q: Who writes the songs? → A: The feature agent, using MGL and offline engines; each file records how it was made.
- Q: Brief targets? → A: Each brief has a JSON sidecar with explicit checkable targets (tempo, metre, key, length, sections) used by the adherence instrument.
- Q: Independent fixtures? → A: The sealed holdout set is R6-245's: a fresh agent with no access to the instruments writes it and commits only its hashes, so the main set and the instruments cannot be tuned to it; R6-235 unseals it after the evidence build freeze; no lead step is involved.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.
- Q: How many sealed holdout briefs does the manifest reference, given the plan text says 12? → A: The built count: 30 briefs, 30 target sidecars and 12 MGL songs (72 file lines plus the set line of sealed.sha256); the plan's "12 briefs" is superseded by what MG-649 sealed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Experiments read one frozen, hashed input set (Priority: P1)

A feature agent running a Round 6 experiment (or the experiment runner on its behalf) needs one fixed set of
inputs: prose briefs, the checkable targets of each brief, MGL songs, the seed list of the planted-transform suite and
the run seeds. The set is pinned by a manifest that records the sha256 of every file and one set hash, so a result
can name exactly which inputs it used, and any change to any input is caught.

**Why this priority**: every experiment of theme T1 pins its inputs by this manifest hash; without it no result is
reproducible.

**Independent Test**: run `governance.r6_fixture_manifest`; it recomputes every file hash and the set hash and
compares them with the manifest.

**Acceptance Scenarios**:

1. **Given** the committed fixture set and its manifest, **When** the governance check recomputes every listed file's
   sha256 and the set hash, **Then** every value equals the manifest and the check passes.
2. **Given** a copy of the set with one byte of one brief changed, **When** the check runs on it, **Then** it fails and
   names the changed file.
3. **Given** a copy of the set with an extra fixture file that the manifest does not list, or a listed file removed,
   **When** the check runs, **Then** it fails and names the unlisted or missing file.
4. **Given** the manifest, **When** a reader looks up its authorship record, **Then** it names the writer as a Claude
   Code agent session (LLM-written plans), the model id and the date.

---

### User Story 2 - Every brief carries checkable targets (Priority: P1)

The adherence instrument and the experiments that score brief adherence need each brief's tempo, metre, key, total
length and ordered section plan as machine-checkable fields, not only as prose, and need to know which of those the
prose actually states.

**Why this priority**: adherence cannot be scored from prose alone; the sidecar is the scoring key.

**Independent Test**: the check validates every sidecar against tests/fixtures/r6/brief-targets.schema.json and checks
that the section bars add up to the length and that each target marked as stated really appears in the prose.

**Acceptance Scenarios**:

1. **Given** the 24 briefs, **When** the check runs, **Then** every brief has exactly one sidecar with the same id and
   every sidecar is valid against the R6-245 schema.
2. **Given** a sidecar whose section bars do not add up to its length, or that lacks a required target, **When** the
   check runs, **Then** it fails and names the sidecar.
3. **Given** a sidecar target marked `stated_in_text: true`, **When** the check looks for that value in the brief
   prose, **Then** the value is found; a planted brief that omits it fails the check.
4. **Given** the 24 briefs, **When** they are grouped by genre and by constraint level, **Then** there are 8 genres
   with 3 briefs each and 3 levels with 8 briefs each, and a higher level states strictly more targets in its prose.
5. **Given** the briefs' target values, **When** the check redraws them from seed 20261203 with the documented draw
   procedure, **Then** they are identical (the briefs come from the seed family 20261203).

---

### User Story 3 - The sealed holdout stays sealed and is referenced by hash (Priority: P1)

The independent sealed holdout set of R6-245 (30 briefs, 30 target sidecars and 12 MGL songs, kept outside the
repository) must be referenced by the manifest only through the hash of its committed seal file, so that experiments
can name it while nothing in this feature reads or copies a sealed file.

**Why this priority**: a leaked or read holdout file would make it worthless as an independent set.

**Independent Test**: the check confirms that the manifest records the sha256 and set hash of
tests/fixtures/r6/holdout/sealed.sha256 and that no file of this fixture set hashes to any hash in the seal.

**Acceptance Scenarios**:

1. **Given** the committed seal file, **When** the check runs, **Then** the manifest's recorded seal sha256 and set
   hash equal the seal file's current values.
2. **Given** a fixture file planted with the bytes of a sealed holdout file (simulated by a planted seal line),
   **When** the check runs, **Then** it fails.
3. **Given** a planted extra file under tests/fixtures/r6/holdout/, **When** the check runs, **Then** it fails.

---

### User Story 4 - A fixture change after a registered run is detectable (Priority: P2)

Once a registered experiment run has recorded the fixture-set hash, the inputs may only change with a deviation entry
that names the new hash; otherwise results and inputs drift apart silently.

**Why this priority**: it protects results already recorded; until the first registered run it is a guard.

**Independent Test**: the check scans the Round 6 results folders for recorded fixture-set hashes and compares them
with the current manifest.

**Acceptance Scenarios**:

1. **Given** no registered results yet, **When** the check runs, **Then** it passes and prints that 0 recorded runs
   were compared.
2. **Given** a planted result record whose fixture-set hash differs from the current manifest and no deviation entry
   in that result's folder naming the current hash, **When** the check runs, **Then** it fails and names the result.
3. **Given** the same planted result plus a deviation entry naming the current set hash, **When** the check runs,
   **Then** it passes.

---

### User Story 5 - Fixtures are written for the project (Priority: P2)

Every brief and song is written for the project; none is derived from a copyrighted song or imitates an artist.

**Why this priority**: project rule (no copied music, no artist imitation) and licence hygiene.

**Independent Test**: every fixture file carries a provenance note; the check refuses fixture text that names an
artist-imitation request ("in the style of", "sounds like", "cover of") and requires each song to declare it was
written for the project.

**Acceptance Scenarios**:

1. **Given** the fixture set, **When** the check runs, **Then** every brief and song has a provenance line stating it
   was written for MidiGenesis by the declared author, and the README lists provenance per file.
2. **Given** a planted brief that asks for a song "in the style of" a named act, **When** the check runs, **Then** it
   fails.

### Edge Cases

- The seal file changes legitimately (R6-245 re-sealed by a later feature): the check fails until the manifest is
  regenerated, and if a registered run exists, a deviation entry is needed.
- A song does not match its brief's targets: the check compares each song's declared key, tempo, metre, total bars and
  section plan with its brief's sidecar and fails on a mismatch.
- CRLF line endings introduced by a checkout setting: hashes are taken on the committed bytes; the fixture folder is
  marked LF-only so hashes stay stable on Windows.
- The shared holdout directory exists on the machine: this feature never opens it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold 24 prose briefs, one per (genre, constraint level) for 8 genres and 3 levels,
  with paraphrased wording: no sentence of six or more words (digits ignored) occurs in two briefs.
- **FR-002**: Each brief MUST have a JSON target sidecar valid against tests/fixtures/r6/brief-targets.schema.json
  giving tempo, metre, key, length in bars and the ordered sections, each with `stated_in_text`; section bars MUST sum
  to the length.
- **FR-003**: Level 1 briefs MUST state tempo, metre and key in prose; level 2 additionally the length; level 3
  additionally the section plan. A target marked stated MUST appear in the prose.
- **FR-004**: The target values MUST be reproducible from seed 20261203 by the documented draw procedure, and the
  check MUST redraw and compare them.
- **FR-005**: The repository MUST hold 24 MGL songs written for the project, song NN realising brief NN's targets
  (key, tempo, metre, total bars, section names and bars) with the product's offline engines and written themes; each
  song MUST carry a provenance comment that records how it was made (author, date, written for MidiGenesis, engines
  and themes only, no copied material) and the brief it realises.
- **FR-006**: The repository MUST hold the planted-transform seed list: one seed per (song, transform) for the seven
  transforms of the planted-transform suite (transpose, re-rhythm, ornament, inner-voice placement, reharmonise,
  fragment, augment), derived from the 20261203 seed family by a documented rule.
- **FR-007**: A manifest MUST list every fixture file with its sha256 and size, the set hash, the run seeds of the
  20261203 family, the authorship record (Claude Code agent session, model id, date, LLM-written plans) and the R6-245
  seal file by its sha256 and its set hash.
- **FR-008**: This feature MUST NOT read, copy or commit any sealed holdout file and MUST use the R6-245 seal file and
  schema unchanged; the check MUST fail when any
  fixture file hashes to a sealed hash or when any path other than sealed.sha256 exists under the holdout folder.
- **FR-009**: The check MUST fail when a recorded registered-run fixture-set hash differs from the current manifest
  without a deviation entry in that run's results folder naming the current set hash.
- **FR-010**: Every fixture MUST be written for the project and not derived from any song: a provenance note per file
  (README.md lists provenance per file), no artist names and no imitation requests ("in the style of", "sounds
  like", "cover of", "like the song", "a la"). This is a provenance statement, not an originality guarantee.
- **FR-011**: The CTest `governance.r6_fixture_manifest` MUST run all checks with `python -I`, run its planted-defect
  self-test first, and print `fixture manifest: OK` on success; its run is recorded under .autonomy/evidence/MG-659/
  (command, exit code, log sha256, revision).
- **FR-012**: The feature MUST make no product change (no src/ code, no CMake change beyond registering the test),
  so the Qt-free core and the offline default are untouched; it makes zero outbound connections, spends 0 USD and
  puts no credentials in fixtures or evidence.

### Key Entities

- **Brief**: prose text asking for a piece; id `main-NN`; genre and constraint level.
- **Target sidecar**: the brief's checkable targets in the R6-245 schema.
- **Song**: an MGL plan written for the project that realises one brief.
- **Planted-transform seed list**: seeds per song and transform for the planted-transform suite.
- **Fixture manifest**: file hashes, set hash, seeds, authorship and the holdout seal reference.
- **Registered-run record**: a result manifest recording the fixture-set hash it ran on, plus its deviation entries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 24 of 24 briefs have a valid sidecar; 24 of 24 songs match their brief's targets.
- **SC-002**: 100% of listed files recompute to their manifest hash, and the set hash recomputes.
- **SC-003**: The manifest names the seal file's sha256 and set hash; 0 sealed files are in the repository.
- **SC-004**: Every planted defect of the self-test (changed byte, unlisted file, missing file, invalid sidecar,
  bars not summing, stated target missing from prose, redraw mismatch, song/brief mismatch, holdout leak, extra
  holdout path, stale seal reference, fixture change after a recorded run, artist-imitation text, shared template
  sentence, seed-list rule mismatch, missing provenance line) makes the check fail; the clean set passes.
- **SC-005**: `governance.r6_fixture_manifest` passes in the windows-msvc-release preset, together with the
  governance and docs suites.

## Assumptions

- The sealed holdout as built (MG-649) has 30 briefs, 30 sidecars and 12 songs; the plan's "12 briefs" is superseded
  by the built count. This feature uses only the committed seal file.
- The fixtures are written by this Claude Code agent session (model id claude-opus-5-5, 2026-12-04); every
  experiment using them declares them LLM-written plans.
- Registered runs record the fixture-set hash under the key `fixture_set_sha256` (or the manifest file hash under
  `fixture_manifest_sha256`) in their result manifest; the runner feature R6-002 adopts these names.
- Song validity against the MGL compiler is checked with the existing offline validator during authoring; the
  governance check itself is build-independent and does not require built binaries.
