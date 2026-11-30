# Feature Specification: MG-157 MGL compiler

**Feature Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` (spec directory `157-mg-157-mgl-compiler`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-157 MGL compiler: Compile validated AST to existing ComposeRequest and canonical Composition with diagnostics and source map. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No duplicate score data model; same seed canonical MIDI stable. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (no rights, credentials, spend or
network involved; the compiler is offline core code).

- Q: Which plan intents does the compiler realize, and how are the others handled? → A: Realized: PPQ, pickup, tempos, meters, key, sections (bars, type, energy start, tension), harmonies (chords, voicing pitch sets, locks), track name/role/instrument/channel/program/engine, section membership, section overrides (engine, params, mute), register (else the instrument's range), engine parameters, section energy (passed as the `energy` parameter to engines that declare it and are not given one explicitly), themes on tracks without an engine (exact notes tiled from each active section start, cut at the section end; velocity 90), exact-note patches. Reported as note `mgl.compile.unrealized` (one per field occurrence, with path): track/override `variation`, track/override `density`, `follow`, a `theme` on a track that also has an engine, theme `development`, section `energy_to` beyond the start value, harmony `cadences` (validated goals, not generated), `phrases` not referenced by anything. Tracks with neither engine nor theme stay empty with note `mgl.compile.empty_track`.
- Q: How are seeds, determinism and provenance defined? → A: Default seed 1. Each cell (track × section) runs the registered engine with the stream `RandomStream(seed).substream("mgl/" + track + "/" + section)` (the registry additionally substreams by engine id). Note ids are allocated after generation in track order, then by (start, pitch, duration, velocity). Composition `seed` = the compile seed; metadata `mgl.compiler` = `mgl-compile-1`, `mgl.seed`, `mgl.source_sha256` (SHA-256 of the canonical plan JSON) — no build version or time, so the canonical MIDI and the composition JSON depend only on plan + seed. "Canonical MIDI" = `midi::writeSmf(midi::compositionToSmf(c))`. Demonstration: 3 compiles per seed byte-equal, text vs JSON form byte-equal, reference digest recorded in the fixture oracle.
- Q: What bounds and edge rules apply? → A: Engine notes are kept only when they start inside the cell's section; their ends are cut to the section end. The registry (MG-051) already confines engine output to the requested bars, so the compiler's check is defensive and reports note `mgl.compile.clipped` (with the count) only if it ever had to clip. Engine errors refuse the compile (`mgl.compile.engine_failed`, path of the track). Limit `maxNotes` (default 1,000,000) refused with `mgl.compile.too_large`. A plan without sections compiles to a skeleton without notes (note `mgl.compile.no_sections`). Without a key the engine context uses C major. Resulting score failing `validateComposition` is refused (`mgl.compile.invalid_score`).
- Q: How does recompiling over a base composition honour locks? → A: Optional `base`. Its time map must equal the compiled one, else `mgl.compile.timeline_mismatch`. Locked base sections must exist in the result with the same label, start and bars (`mgl.compile.locked_section`). Locked base chords must be reproduced exactly by the plan harmony (`mgl.compile.locked_chord`; same rule as `applyHarmony`). A locked base track (matched by name) is copied unchanged, keeping its notes, controls, channel, program and id; if the plan has no such track: `mgl.compile.locked_track`. Locked notes of unlocked base tracks are kept with their ids; generated notes of the same pitch overlapping them are dropped. Patches then apply with their own lock rules. Any refusal returns no composition and the base is never modified (it is a const input).
- Q: What does the compose-request projection produce? → A: `gen::ComposeRequest` with title, first tempo, key (tonic pitch class + mode), first meter, explicit sections (label = section name, type default `custom`, bars, energy default 0.5), roles = track roles in order, `strategyOverride[role]` = the first engine track of that role, seed; preset `progressive_trance` (the request default). Every intent the request cannot carry is a note `mgl.compile.request_lossy` (later tempos/meters, pickup, PPQ, harmonies, themes, phrases, patches, register, params, overrides, instruments, channels, programs, duplicate roles, tracks without engine). A plan that cannot be expressed at all (no sections) is still projected (preset form) with a note. The projection never generates.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn a plan into the score of record (Priority: P1)

A composer (or an assistant acting for them) writes an MGL plan: tempo, key, meter, sections, harmony,
themes, tracks with engines, exact-note patches. MidiGenesis compiles the plan into the one canonical
composition the rest of the product already uses (tracks, notes, chords, sections, time map), using the
existing registered generators, so the result can be played, exported, analysed and edited like any
other composition.

**Why this priority**: Without compilation an MGL plan produces no music; this is the feature's core.

**Independent Test**: Compile the reference plan and a generator-free plan; check the composition's
time map, sections, chords, tracks and notes against hand-computed expectations.

**Acceptance Scenarios**:

1. **Given** a valid plan with sections, a harmony and tracks with registered engines, **When** compiled with a seed, **Then** the result is a valid composition whose sections, chords, track names/roles/channels/programs and time map match the plan, and every engine track holds notes only inside its active sections.
2. **Given** a plan whose tracks state a theme and no engine, **When** compiled, **Then** the theme's exact notes are repeated from the start of each active section and cut at the section end.
3. **Given** a plan with exact-note patches, **When** compiled, **Then** the patches are applied to the compiled composition with the existing patch rules.
4. **Given** an invalid plan (semantic, time, harmony, motif, arrangement or patch error), **When** compiled, **Then** no composition is produced and the diagnostics carry the stable codes and paths of the failing rules.

---

### User Story 2 - Same plan and seed, same MIDI (Priority: P1)

The same plan compiled with the same seed always produces the byte-identical canonical MIDI file, on
every run and build configuration; a different seed may change generated material but never the plan
structure.

**Why this priority**: Acceptance criterion "same seed canonical MIDI stable"; reproducibility is a
project principle.

**Independent Test**: Compile each fixture plan several times per seed and compare the MIDI bytes; compare
against a recorded digest; compile with another seed and check that structure is unchanged.

**Acceptance Scenarios**:

1. **Given** a plan and seed, **When** compiled repeatedly, **Then** the exported MIDI bytes are identical, and equal to the recorded digest for the reference fixture.
2. **Given** the same plan in text form and in JSON form, **When** compiled with the same seed, **Then** the MIDI bytes are identical.

---

### User Story 3 - Source map and diagnostics (Priority: P2)

A user or assistant looking at a note, chord, section or track in the compiled composition can find the
plan statement that produced it (path and text location), and the compiler reports which plan intents it
could not realize, so nothing is silently ignored.

**Why this priority**: Needed by preview/dry run (MG-160), patches (MG-159) and the studio editor.

**Independent Test**: For every compiled note, chord, section and track there is exactly one source-map
entry pointing to an existing plan path; unrealized intents produce note diagnostics.

**Acceptance Scenarios**:

1. **Given** a compiled plan, **When** looking up any note id, **Then** the source map names its track statement, section and origin (engine, theme or patch).
2. **Given** a plan using intents the compiler does not realize (for example variation amount), **When** compiled, **Then** a note diagnostic names each such field.

---

### User Story 4 - Projection to the existing compose request (Priority: P2)

Tools built on the existing song request (batch, campaign, bundle reproducibility) can receive the
nearest equivalent request of a plan, with every intent that the request cannot express reported.

**Why this priority**: Named in scope; keeps one generation path for existing tools.

**Independent Test**: Project the reference plan; compare request fields with hand-written values and the
list of reported losses.

---

### User Story 5 - Recompile over an existing composition without breaking locks (Priority: P2)

A user who locked tracks, notes, chords or sections in a composition recompiles the plan over it: locked
material is kept exactly, and if the plan contradicts a lock the compile is refused with a typed reason and
nothing changes.

**Why this priority**: Project hard rule: every operation honours locks.

**Independent Test**: Lock a track, some notes, a chord and a section in a compiled composition, recompile
with another seed, and check that locked material is byte-identical; change a locked chord or section in
the plan and check the typed refusal.

### Edge Cases

- Plans without sections (nothing to generate: tracks are empty and a note says so), without harmony (no chords), without key (C major context for engines).
- Pickup bars, meter and tempo changes, PPQ other than 480.
- Muted section overrides, tracks limited to some sections, override engines and parameters.
- Engine output outside its section (clipped to the section) or invalid.
- A plan that would produce more notes than the compile limit.
- Recompile when the base composition has a different time map or locked sections that the plan moves.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compiler MUST accept only plans that pass all existing validation stages (semantic, time, harmony, motif, arrangement, patch) and MUST return no composition when any stage reports an error.
- **FR-002**: The compiled output MUST be the existing canonical composition; the compiler MUST NOT introduce another score representation (the source map holds only identifiers, paths and locations).
- **FR-003**: Sections, time map, key, chords (with harmony locks) and tracks (names, roles, channels, programs, engines) MUST come from the existing arrangement and harmony compilation.
- **FR-004**: Engine tracks MUST be generated per active, unmuted section with the existing registered generators, using the section's bars, the register (or instrument range), the plan parameters, and the section energy where the engine takes an energy parameter.
- **FR-005**: Compilation MUST be deterministic: the same plan and seed produce byte-identical canonical MIDI.
- **FR-006**: Exact-note patches MUST be applied after generation with the existing patch rules; their failures refuse the compile.
- **FR-007**: The compiler MUST produce a source map covering every track, section, chord and note of the result.
- **FR-008**: Plan intents not realized by the compiler MUST be reported as note diagnostics.
- **FR-009**: A projection of the plan to the existing compose request MUST be available, reporting every lost intent.
- **FR-010**: When compiling over a base composition, locked tracks, notes, chords and sections MUST be preserved exactly or the compile refused with a typed diagnostic and no output.
- **FR-011**: Compilation MUST be bounded (notes limit) and perform no file, network or process access; it MUST be available in the core-only build.
- **FR-013**: Composition metadata MUST record the compiler identity, seed and the SHA-256 of the canonical plan JSON, and nothing time- or build-dependent.
- **FR-012**: Existing MGL fixtures, canonical JSON, diagnostics and historical gates MUST remain unchanged.

### Key Entities

- **Compile options**: seed, generator registry, optional base composition, limits.
- **Compile result**: the composition (or none), diagnostics, source map, applied-patch report.
- **Source map entry**: score path (track, section, chord or note ids), plan path, text location, origin.
- **Request projection**: the existing compose request plus loss diagnostics.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a generator-free fixture plan the compiled notes, chords and sections equal hand-computed expectations exactly.
- **SC-002**: For every compile fixture, 3 compiles per seed produce identical MIDI bytes; the reference fixture equals its recorded digest; text and JSON forms give identical bytes.
- **SC-003**: 100% of compiled tracks, sections, chords and notes have exactly one source-map entry pointing to an existing plan path.
- **SC-004**: 100% of negative-manifest plans are refused with the expected code and no composition.
- **SC-005**: Recompiling over a composition with locks leaves 100% of locked material unchanged, and plans contradicting locks are refused.
- **SC-006**: All historical tests remain green in Debug, Release and core-only builds.

## Assumptions

- MGL version 1 with the MG-152..MG-156 additions is the input; the compiler adds no new syntax.
- Generators are called, never modified; their outputs are those of the documented catalog.
- Non-goals: humanization, groove, orchestration passes and automatic theme recurrence of the song engine (the plan states its own material); audio rendering; decompilation (MG-158); patch transactions with undo (MG-159); dry run (MG-160); CLI (MG-161).
