# Feature Specification: MG-252 Catalog integration

**Feature Branch**: `worktree-agent-ac4a3719acb52cdd6` (spec directory `252-mg-252-catalog-integration`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-252 Catalog integration: Register and document all new strategies with stable IDs, parameter schemas, provenance, fixtures and opt-in defaults. Make every round-2 strategy fully integrated — discoverable and usable through the catalog, CLI (`midigenesis catalog`, compose with strategy selection), MGL engine names, genre profiles where relevant, the MCP generator tools, and studio lists that enumerate the registry (no new GUI). Add a Qt-free integration check (CTest, every preset) that every registered strategy has complete metadata (id, name, category, roles, parameters with ranges, provenance, description), runs on the catalog fixture deterministically, is reachable by id from the CLI/MGL paths, and that category/role vocabularies are consistent; plus an enforced count target (>= 250, fails below). Document results in docs/catalog. Fix integration gaps with minimal registration/metadata changes; never change existing fixture hashes or the 118 baseline. Acceptance: At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner
approval. No genuine blocker found.

- Q: What is the category vocabulary the check enforces? → A: A closed, documented list of the 36 categories in use at the start of the feature (accompaniment, ambient, arpeggio, automata, bass, canon, chaos, counterpoint, drums, energy, expectation, expression, form, fractal, graph, groove, idiom, lsystem, math, melody, minimalism, motif, orchestration, phrase, progression, rhythm, search, sequence, serial, spectral, stochastic, technique, texture, tonal, transition, voice_leading); a new category needs an explicit vocabulary edit plus documentation. Roles are the `TrackRole` names.
- Q: How is "distinct" counted for the >= 250 target? → A: Ids are unique, names are unique and each committed fixture fingerprint (seed 2026, default parameters) is unique across ids; the existing shared-stream alias check in `test_catalog` remains. Semantic near-duplicates across seeds are MG-253's concern.
- Q: Must CTest drive the CLI binary for every id, or is a sample enough? → A: CLI describe/run is exercised for every id by one CMake-script test that lists ids via `midigenesis catalog` and runs `midigenesis catalog <id>` for each, comparing fingerprints to the committed fixtures; CLI composition (`generate --strategy`) is exercised once per role served by the catalog plus negative cases, because the compose path for every id is already covered in-process by the MGL compile check (which routes the engine through the same compose request override).
- Q: What resource bound applies to the check? → A: In-process integration check under 120 s in Release and under 300 s in Debug (CTest TIMEOUT 600); the CLI loop under 300 s. Measured times are recorded in the evidence log.
- Q: What does the MGL compile reachability use? → A: The catalog fixture as a plan: `MGL 1`, `KEY D_MINOR`, `TEMPO 128`, one 8-bar section, `HARMONY { i | VI | III | VII | i | VI | III | VII }`, a single track `ENGINE <id>; ROLE <first role>`; it must compile without error diagnostics and the track must contain at least one note. (Revised during implementation: a 2-bar chordless plan was measured first and 48 strategies refuse it by design with typed infeasible errors, e.g. counterpoint needs >= 4 bars, tonal plans >= 8 bars, voice leading needs chords.)
- Q: What if a genre profile assigns a strategy to a role it does not declare? → A: Reported as a cross-role use, not a gap: the compose engine renders any strategy in the assigned role's register and profiles/roles are left unchanged (changing declared roles would alter MCP role filters). Each distinct cross-role use must compile through MGL in that role. Decided during implementation after measuring 31 distinct cross-role uses in 52 profiles.

## Baseline (before this feature)

At the start of the feature the builtin registry holds 292 strategies: the 118 frozen round-1 strategies
(`tests/fixtures/catalog_baseline_118.json`) and 174 round-2 strategies registered by MG-222..MG-249. Committed
fixtures (`docs/catalog/fixtures.json`) cover all 292. `midigenesis catalog` lists them, but the CLI has no way
to select a strategy for a track when composing and no way to describe or run a single strategy by id. MGL
engine names, the MCP generator tools and the studio count read the registry directly. There is no single
check that ties metadata completeness, vocabulary consistency, per-path reachability and the >= 250 target
together, and the target itself is not enforced anywhere (only `>= 100` in `test_catalog`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every strategy is complete and counted (Priority: P1)

A maintainer wants one check that proves the catalog holds at least 250 distinct, valid strategies, each with
complete metadata (stable id, name, version, category, roles, parameter ranges with in-range defaults,
provenance, description) drawn from documented category and role vocabularies, and fails loudly if any of
that regresses.

**Why this priority**: This is the feature's acceptance target.

**Independent Test**: Run the integration check in any preset; it prints the count against the target and the
number of metadata/vocabulary gaps, and exits non-zero on any gap or a count below 250.

**Acceptance Scenarios**:

1. **Given** the builtin catalog, **When** the check runs, **Then** it reports `>= 250` strategies, 0 metadata gaps, 0 vocabulary gaps and exits 0.
2. **Given** a registry with fewer than 250 entries (negative fixture), **When** the target check runs, **Then** it fails and names the shortfall.
3. **Given** an entry with an empty provenance, an unknown category, a parameter whose default is outside its range, or an id that does not match the published id pattern, **When** the check runs on that registry, **Then** it reports that specific gap.

---

### User Story 2 - Every strategy is reachable by id from every user path (Priority: P1)

A composer selects any strategy by id from the command line (list, describe, run on the fixture, or compose a
song with the strategy assigned to a role), from an MGL `ENGINE` statement, or through the MCP generator tools,
and gets the same deterministic result.

**Why this priority**: Registration that cannot be reached from the user paths is not integration.

**Independent Test**: For every id: MGL semantic validation accepts `ENGINE <id>`; an MGL document using it
compiles; the CLI describes and runs it and its fingerprint equals the committed fixture; the CLI composes a song
with it for a role it serves (sampled per role in CTest).

**Acceptance Scenarios**:

1. **Given** any registered id, **When** `midigenesis catalog <id>` runs, **Then** it prints the metadata and a fixture fingerprint equal to `docs/catalog/fixtures.json`.
2. **Given** any registered id and one of its roles, **When** a one-section MGL document with `ENGINE <id>; ROLE <role>` is compiled, **Then** it compiles without errors and the track contains notes from that engine.
3. **Given** `midigenesis generate --strategy <role>=<id>`, **When** the id is registered, **Then** the song uses it for that role; **When** the id or role is unknown, **Then** the CLI exits with a validation error naming it.

---

### User Story 3 - Documented integration results (Priority: P2)

A reviewer reads `docs/catalog/integration.md` to see the count against the target, counts per category and
role, per-path reachability, genre-profile references and any gaps found and fixed.

**Why this priority**: Evidence for review; generated, so it cannot drift silently.

**Independent Test**: The check regenerates the report and fails if the committed copy is stale.

**Acceptance Scenarios**:

1. **Given** the committed report, **When** the check runs, **Then** the generated report is identical (line endings ignored).

### Edge Cases

- A genre profile or preset that names a strategy id that does not exist: gap. A strategy used for a role it does not declare: listed as a cross-role use and compiled in that role (gap only if that fails).
- A strategy disabled at runtime: still listed, refused by run (existing behaviour, unchanged).
- Strategy ids longer than the MCP id limit (64) or parameter names beyond 32 characters: gaps (they would be unreachable through MCP).
- Duplicate names or ids: gaps (existing `test_catalog` also rejects).
- A strategy that produces no notes on the fixture or notes outside span/register: gap.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The integration check MUST verify for every registered strategy: id matches `^[a-z][a-z0-9_]{0,63}$` and is unique; non-empty unique name; version >= 1; category in the closed, documented category vocabulary (see Clarifications); at least one role, all from the role vocabulary, without duplicates; description of at least 20 characters; non-empty provenance; each parameter has a name matching `^[a-z][a-z0-9_]{0,31}$`, unique within the strategy, min < max, finite values, default within [min, max] and a non-empty description.
- **FR-002**: The check MUST run every strategy on the catalog fixture twice and require identical, non-empty, valid output (in span, in register for pitched roles, velocity 1..127) and a fingerprint equal to the committed fixture.
- **FR-003**: The check MUST enforce a count target of at least 250 registered, distinct strategies and fail below it; distinctness is the committed fixture fingerprint being unique per id.
- **FR-004**: The check MUST prove reachability by id through the MGL path (semantic validation and compilation with the strategy as a track engine for its first role).
- **FR-005**: The CLI MUST offer `midigenesis catalog <id>` (metadata plus fixture fingerprint) and `midigenesis generate --strategy ROLE=ID[,ROLE=ID...]`; unknown ids/roles are validation errors (exit 5).
- **FR-006**: The check MUST verify that every strategy referenced by a genre profile exists in the registry; a use for a role the strategy does not declare is listed as a cross-role use and MUST compile through MGL in that role.
- **FR-007**: The check MUST write/compare a generated report `docs/catalog/integration.md` and fail when the committed copy is stale.
- **FR-008**: The 118 baseline fingerprints and all 292 committed fixture hashes MUST remain unchanged; no strategy is added or removed.
- **FR-009**: The check MUST be Qt-free and run in every preset including the core-only preset.
- **FR-010**: Negative fixtures MUST demonstrate that the check detects each gap class (metadata, vocabulary, count, determinism/fixture mismatch).

### Key Entities

- **Strategy metadata**: id, name, version, category, roles, description, provenance, parameter specs.
- **Vocabularies**: the documented category list and the role list (`TrackRole` names).
- **Integration report**: count vs target, per-category/per-role counts, per-path reachability counts, profile reference results, gap list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of registered strategies (at least 250) pass metadata, vocabulary, determinism and fixture checks.
- **SC-002**: 100% of registered strategies are reachable by id through the MGL compile path and the CLI describe/run path; at least one strategy per role is composed through the CLI.
- **SC-003**: The check fails for each of the four negative gap classes.
- **SC-004**: 0 committed fixture hashes change; the 118-strategy baseline still verifies.
- **SC-005**: The in-process check completes in under 120 s (Release) / 300 s (Debug); the per-id CLI loop in under 300 s.

## Assumptions

- The MCP generator tools already resolve strategies from the registry and are checked for every id by `core.mcp_standalone` (MG-187); this feature adds only the static id/parameter-name pattern checks the MCP schemas impose and documents the existing coverage rather than editing `src/mcp`.
- The studio enumerates the registry only for a count (engine count in the model manager); no studio list needs changing and no GUI is added.
- Arrangement templates reference roles, not strategies, so template integration is limited to the existing template compile tests.
- Non-goals: new strategies, algorithm changes, GUI changes, MCP or MGL code changes.
