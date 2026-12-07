# Feature Specification: E44 engine-family factor (`--engine-family`)

**Feature Branch**: `feat/mg-897-e44-engine-family` (spec directory `897-mg-897-e44-engine-family-factor-engine-family-on`)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-897, Round 6 amendment e44family1206 (owner decision 2026-12-06 evening, "Want 480", said in the PM
session about 7:45 PM EST and relayed by the PM). E44 realises the 24 R6-004 songs at 5 frozen seeds with 4 engine
families (480 untouched realisations) as registered; the studio CLI gains `--engine-family declared|primary|alternate|
contrast`. The family rules are the contract docs/lab/engineering/rounds/round6/contracts/engine-families.md (fixed
before any E44 run; research recorded them as pre-run in docs/lab/paper/v2/deviation-log.md). It lands before the
MG-769 evidence freeze.

## Clarifications

### Session 2026-12-06

Answers from the lead's and research's binding rules (relayed by the lead, 2026-12-06); nothing asked.

- Q: How is `contrast` chosen? -> A: By a rule over registry facts, never by a measured property: the first enabled
  engine in ascending id order whose registered roles include the track role and that is neither fallback-chain engine
  1 or 2 nor the declared engine (contract engine-families.md; FR-001).
- Q: What happens to a cell whose pick is its declared engine, or that has no pick? -> A: It stays declared and is
  counted as kept-declared per family and per song; never dropped, never re-picked (FR-003, FR-010).
- Q: Do families touch THEME or PHRASE cells? -> A: No; those are authored notes, unchanged, and counted per song as
  authored cells (FR-002, FR-007).
- Q: Which engine mode, humanize and groove does E44 use with families? -> A: Default engine mode, shipped humanize and
  groove, the same briefs and the 5 frozen seeds (FR-010).
- Q: What is the analysis unit with 480 rows? -> A: The song (24 clusters); the bootstrap resamples songs then
  realisations; no exclusions beyond registered technical failures (FR-010).
- Q: May a family be changed after a look at E44 output? -> A: No; no family is chosen, dropped or replaced after any
  E44 output, and the rules or the derived table change only through the lead before the run of record (Assumptions).
- Q: May MG-897's tests compute metrics on R6-004 songs? -> A: No; development fixtures only, no metric matrix or
  effective number on any R6-004 realisation before the run of record (FR-013).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Realise a song with a named engine family (Priority: P1)

The research lead (or the E44 runner) realises one MGL song at one seed with a named engine family on the two studio
commands that realise songs for experiments (`studio validity matrix`, the E44 source, and `studio reproduce`), and
reads which family was used and how it touched the song's cells.

**Why this priority**: Without it E44 cannot reach its registered 480 realisations; everything else builds on it.

**Independent Test**: On one development song, run each command once without the option and once per family, twice
each; compare hashes and the family block.

**Acceptance Scenarios**:

1. **Given** a development song and seed 20261203, **When** either command runs without `--engine-family`, **Then**
   the output is byte-identical to the build before MG-897 (pinned hash) and has no engine-family block.
2. **Given** the same song and seed, **When** it runs with `--engine-family declared`, **Then** the realisation is
   byte-identical to the run without the option and the result names `declared` with 0 substituted cells.
3. **Given** the same song and seed, **When** it runs with `primary`, `alternate` or `contrast`, **Then** each gives the
   same bytes on a repeat run, names the family and has at least one substituted cell; primary and alternate are
   distinct from each other and from declared; a family whose substitute refuses every substituted cell (contrast on
   this song: the bass substitute needs sections of at least five bars) has every substituted cell counted as fallback
   and equals the realisation of chain engine 1 (primary).
6. **Given** a longer development song whose sections every substitute accepts (tests/fixtures/album/01_ignition.mgl),
   **When** either command runs with each family, **Then** the four realisations are distinct and each is identical on
   repeat.
4. **Given** an unknown family name, **When** either command runs, **Then** it exits 2 with
   `studio.usage.engine_family` and writes nothing.
5. **Given** a MIDI file as input, **When** `studio validity matrix --engine-family primary` runs, **Then** it exits 2
   with `studio.usage.engine_family` (a family applies only to an MGL plan).

---

### User Story 2 - Families follow the frozen contract rules (Priority: P1)

The research lead needs the four families to be exactly the contract's rules over registry facts, so that no family
can have been picked, tuned or replaced after looking at any output.

**Why this priority**: The families are a design factor of a registered experiment; a drift would be a protocol
deviation.

**Independent Test**: Recompute the per-role table from the registry and compare with the contract's derived table;
compile development songs with each family and inspect the cell counts and the authored notes.

**Acceptance Scenarios**:

1. **Given** the built-in registry, **When** the family pick is computed for each of the 13 track roles, **Then** it
   equals the contract's derived table row for primary, alternate and contrast (first candidate, and the second when
   the declared engine is the first), and primary/alternate equal the role's fallback chain positions 1 and 2.
2. **Given** a cell whose pick equals its declared engine, a role with no contrast candidate, or a chain too short,
   **When** the song is realised with that family, **Then** the cell keeps its declared engine and is counted as
   kept-declared, never dropped or re-picked.
3. **Given** a song with THEME or PHRASE cells, **When** it is realised with any family, **Then** those cells' notes
   are identical to the run without the option and their count is reported.
4. **Given** a substitute engine that fails in a section, **When** the song is realised, **Then** the per-section
   fallback of MG-636 writes it with the announced warning and the cell is counted as fallback.

---

### User Story 3 - E44 runs 480 realisations in 24 song clusters (Priority: P1)

The research lead runs the registered E44 analysis; it realises every song at every frozen seed with every family and
reports per family how many realisations are distinct and how the cells were treated.

**Why this priority**: This is the owner's decision ("Want 480"); E44's run of record uses it after the freeze.

**Independent Test**: The research.r6_e44 test on a simulated studio CLI (24 planted songs) and a bounded dry run of
the real entry on development songs planted under the R6-004 file names.

**Acceptance Scenarios**:

1. **Given** the 24 song files and 5 seeds, **When** the E44 analysis runs, **Then** it makes 480 realisation calls
   (one per song, seed and family), reports 480 planned and expected rows, the observed rows and 24 clusters.
2. **Given** a completed run, **When** the result is read, **Then** for each family it lists observed and planned
   rows, distinct realisations (piece sha256), and the substituted, kept-declared, fallback and authored cell counts,
   with kept-declared, fallback and authored counts per song.
3. **Given** crashed calls, **When** the analysis runs, **Then** they are excluded only as registered technical
   failures, counted and listed, never resent, and the planned row count stays 480.
4. **Given** the bounded dry run, **When** it runs on development songs, **Then** it reports 3 songs x 2 seeds x 4
   families = 24 rows with every family distinct per song and seed, and no metric matrix is computed on any R6-004
   realisation.

### Edge Cases

- A track role with no engine registering it (`other`): contrast keeps every such cell declared (counted).
- A role whose contrast candidates are exhausted by the declared engine (`winds`, `brass`, `guitar` when declared is
  the only candidate): the cell stays declared (counted).
- A substitute that refuses a section (for example `af_ground_bass`, the bass contrast pick, needs at least five bars,
  `form.infeasible`): the MG-636 per-section fallback writes chain engine 1 with the announced warning and the cell is
  counted as fallback; when every substituted cell falls back, the family's realisation equals primary's. This is
  reported in the per-family coverage (FR-010), never re-picked.
- A muted cell: not realised in any family and not counted.
- A cell parameter the substitute does not declare: dropped for that cell; a declared one is clamped to its range.
- The `density_mode` track parameter (not an engine parameter) is kept for the substitute.
- `--engine-family` with `--project` (a stored song): the matrix refuses it (needs `--input` with an MGL plan).
- `studio reproduce --engine-family` on a stored song realised with a family: the replay uses the same family, so it
  reproduces.
- Combined with `--engine-mode boundary-aware` on reproduce: allowed by the command, but E44 never uses it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The four engine families are exactly the rules of docs/lab/engineering/rounds/round6/contracts/
  engine-families.md: `declared` keeps every cell's declared engine; `primary` and `alternate` use positions 1 and 2
  of the role's MG-636 fallback chain; `contrast` uses the first enabled registry engine, in ascending id order, whose
  registered roles include the track role and that is neither chain engine nor the declared one. Only registry facts
  are used (role, registered roles, ids, enabled state, chain order); no metric, output feature or listening target.
- **FR-002**: A family applies to ENGINE cells only. THEME and PHRASE cells, harmony, form, tempo, key, patches and
  every other plan field are unchanged.
- **FR-003**: A cell stays declared when the pick equals its declared engine, the chain has too few entries or no
  contrast candidate exists; it is counted as kept-declared and never dropped or re-picked.
- **FR-004**: A substitute engine keeps only the cell parameters it declares, each clamped to its declared range (the
  MG-636 fallback rule); the `density_mode` track parameter is kept.
- **FR-005**: An engine failure in a section with a substitute falls back through the MG-636 per-section chain with the
  compiler's announced diagnostic `mgl.compile.engine_fallback` (unchanged MG-636 behaviour; the two commands do not
  forward compile diagnostics today) and is counted as fallback in the `engine_family` block, so it is never silent.
- **FR-006**: `studio validity matrix` and `studio reproduce` accept `--engine-family declared|primary|alternate|
  contrast`. Without the option every output of both commands is byte-identical to the build before MG-897;
  `declared` gives the same realisation bytes as no option.
- **FR-007**: With the option, the result carries an `engine_family` block naming the family and the counts of engine
  cells, substituted, kept-declared, fallback and authored (theme/phrase) cells; neither command prints a seams block
  today, so no seams block changes (a later seams block on these commands names the family too).
- **FR-008**: An unknown family exits 2 with `studio.usage.engine_family`; `studio validity matrix --engine-family`
  without an MGL `--input` exits 2 with the same code.
- **FR-009**: The same plan, seed and family give byte-identical output on repeat.
- **FR-010**: The E44 analysis realises every song at every frozen seed with each family in contract order (24 x 5 x 4
  = 480 calls), default engine mode, shipped humanize and groove, and reports the design check (planned, expected and
  observed rows, clusters) and per-family coverage (distinct realisations by piece sha256, cell counts, per-song
  kept-declared, fallback and authored counts). Nothing is dropped beyond the registered technical failures; the unit
  is the song (24 clusters) and the bootstrap stays songs then realisations.
- **FR-011**: The recorded-plan stratum of E44 is unchanged (each recorded plan realised once, without a family).
- **FR-012**: The command catalog, the CLI reference, the parity map and the studio client API name the option on both
  commands.
- **FR-013**: No-peek: MG-897's tests use development songs only (tests/fixtures/album, tests/r6/boundary_melody); no
  metric matrix or effective number is computed on an R6-004 realisation; nothing under out/r6-holdout is read.
- **FR-014**: No file of the seam code map (tests/r6/seams/seam_contract_frozen.cmake) changes, and no engine or
  compiler source refers to a held-out measure; the core stays Qt-free and offline.

### Key Entities

- **Engine family**: one of declared, primary, alternate, contrast; a rule mapping (track role, declared engine) to the
  realising engine or to "stays declared".
- **Family counts**: per realisation, the numbers of engine cells, substituted, kept-declared, fallback and authored
  cells.
- **E44 realisation row**: song, seed, family, status, piece sha256, cell counts, metric values.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the pinned development song and seed, output without the option matches the pinned pre-feature hash
  on both commands (2 of 2), and `declared` matches it (2 of 2).
- **SC-002**: On development songs whose sections every substitute accepts (the album fixtures, 2 seeds), the 4 families
  give 4 distinct realisations, each identical on repeat (100%); on the pinned 4-bar-section song, primary and
  alternate are distinct and every contrast substitution is counted as fallback.
- **SC-003**: The recomputed per-role table equals the contract's derived table for 13 of 13 roles.
- **SC-004**: The E44 analysis on the simulated CLI makes 480 realisation calls and reports 480 rows in 24 clusters,
  120 per family; the bounded real dry run reports 24 rows, 6 distinct per family.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(core\.r6_engine_family|cli\.r6_engine_family|research\.r6_e44)$"`
  passes, and the full Release suite shows no new failure.

## Assumptions

- The families were fixed in the contract before any E44 output (lead decision 2026-12-06 under the owner's "Want 480";
  research recorded it pre-run); a change after any E44 output needs a registered deviation.
- The pinned hashes were captured with pre-MG-897 builds of main and of the slot, which agree.
- MG-801 (E44) owns its spec; this feature changes the E44 analysis and its test to the 480 design. MG-801's spec.md
  stays unchanged; specs/801-*/amendments/001.md records that MG-897 replaces its preregistration mismatch 1 and the
  120-row design, and MG-801's ledger notes name that amendment.
- The family is not stored in the song (the stored score of a family realisation records no family); reproducing a
  stored family realisation needs the same `--engine-family`.
- MG-769 (evidence build freeze) waits on MG-897 (its next_action names it).
- Predecessors (plan entry): MG-801 (E44 analysis), MG-722, MG-760, MG-651, MG-652; the substitution reuses the MG-636
  fallback chain and per-section fallback.
