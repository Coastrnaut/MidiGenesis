# Feature Specification: MG-254 Advanced generator composition

**Feature Branch**: `worktree-agent-a4396ff705c70cfd1` (spec directory `254-mg-254-advanced-generator-composition`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-254 Advanced generator composition: Allow pipelines of motif, harmony, rhythm, arrangement and expression transformations with typed compatibility. Composable, declarative generator pipelines (JSON schema midigenesis.pipeline v1): generate stages run registered catalog strategies; conditioning stages derive one layer from another (a bass following a generated melody on chord tones; rhythm from one layer with pitches from another); motif/harmony/rhythm/expression transforms applied in declared order; arrangement stages layer/merge outputs. Typed compatibility (pitched vs percussion layers, role support), deterministic per seed with stage-local substreams, bounded (stages, layers, notes, bars), lock-aware and transactional when writing into a composition (locked tracks refused, locked notes byte-identical, failure leaves the composition unchanged), typed errors, per-stage provenance (strategy id/version, params, seed substream, fingerprints). Measurable acceptance: Pipeline order, provenance and bounded failure tests, plus exact composition-property tests (identities, order sensitivity, conditioning invariants). Use existing MidiGenesis code (GeneratorRegistry, motif transforms, groove, humanize) and preserve historical gates (no change to the 292 strategies, catalog fixtures or the 118 baseline)."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner
approval. No genuine blocker found.

- Q: How are pipeline outputs bound to composition tracks when applied? → A: Each output names a role; it targets the first track with that role (or an explicit track id). If none exists a new unlocked track with the role's default instrument is created. A locked target is refused with `pipeline.locked_track`; there is no fallback to another track.
- Q: What exactly does the follow (bass follows melody) operation produce? → A: Deterministic, no randomness: the grid has one point every `every` beats (default 1) from the region start; for each grid point the first source onset at or after it and before the next grid point is selected; each selected onset yields one note lasting until the next selected onset (capped at the region end), pitched at the highest chord tone (chord at that onset, else the tonic triad of the key) inside [low, high] and strictly below the sounding source pitch. Onsets with no admissible pitch are skipped and counted in the provenance.
- Q: When is a layer percussion, and which operations accept it? → A: A layer is percussion when generated for the drums or percussion role (and inherits through every later operation). Pitch-changing operations (transpose, invert, snap to chord, clamp range, sequence, follow as source, pitch source of rhythm/pitch) refuse percussion with `pipeline.type_mismatch`; timing and expression operations (retrograde, augment, diminish, quantize, groove, velocity, humanize, articulation) accept both; octave doubling is pitched only; merge requires one type.
- Q: What happens to material that a transform moves outside the region? → A: Layers may extend beyond the region during the pipeline (the CLI writes full layers); when applying to a composition, notes with onsets outside the region are dropped and durations clipped at the region end, both counted in the apply report.
- Q: What are the exact time semantics of retrograde, augmentation and diminution? → A: Relative to the region start S and end E: retrograde maps a note [s, e) to [S + E - e, S + E - s); augment by k maps start to S + (s - S) k and duration to d k; diminish by k maps start to S + (s - S) / k and duration to d / k with integer division, refused with `pipeline.bad_param` when a duration would fall below 1 tick. Diminish(k) after augment(k) is the identity.

## Baseline (before this feature)

The catalog holds 292 registered strategies (MG-253). Each strategy runs alone: a song preset or the CLI picks one
strategy per role, and selective regeneration (MG-113) replaces a region of one track with one strategy. There is
no way to chain strategies (one strategy's output feeding another), to take the rhythm of one result and the
pitches of another, or to apply an ordered list of motif / harmony / expression transforms to a generated line,
and no record of how such combined material was produced.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Declare and run a pipeline (Priority: P1)

A composer writes a short declarative pipeline: generate a melody with one catalog strategy, invert and
retrograde it, generate a drum pattern with another, and merge layers. Running it with the same seed always gives
identical notes, and the result lists, stage by stage, what was run, with which parameters and seed stream, and a
fingerprint of every intermediate layer.

**Why this priority**: Composition of existing strategies is the feature; everything else builds on it.

**Independent Test**: Run a fixture pipeline twice with one seed (identical fingerprints), once with another seed
(the generated layers change), and compare each stage's record with an independent re-run of the strategy alone.

**Acceptance Scenarios**:

1. **Given** a valid pipeline, **When** it is run twice with seed 7, **Then** every layer and the provenance record are identical.
2. **Given** a generate stage, **When** its layer is compared with running the same strategy directly with the stage's input and seed stream, **Then** the notes are identical.
3. **Given** transforms listed in an order, **When** the list is reversed for a non-commuting pair, **Then** the result differs, and each order matches a hand-computed oracle.

---

### User Story 2 - Condition one layer on another (Priority: P1)

A composer makes a bass that follows a generated melody (bass notes only where the melody has onsets on chosen
beats, pitched on chord tones of the harmony below the melody), or combines the rhythm of a groove strategy with
the pitch sequence of a melody strategy.

**Why this priority**: Conditioning is what distinguishes a pipeline from running strategies side by side.

**Independent Test**: Check the conditioning invariants on fixture outputs: follow-layer onsets are a subset of
the source onsets, every follow pitch lies in the range, is a chord tone at its onset (when harmony exists) and is
below the simultaneous source pitch; a rhythm/pitch combination has exactly the rhythm layer's onsets and
durations and the pitch layer's pitch sequence cycled.

**Acceptance Scenarios**:

1. **Given** a melody layer and chords, **When** a follow stage runs, **Then** all follow invariants hold for every note.
2. **Given** a rhythm layer and a pitch layer, **When** a rhythm/pitch stage runs, **Then** the output timing equals the rhythm layer and pitches equal the pitch sequence cycled in onset order.
3. **Given** a percussion layer as pitch source, **When** the pipeline is validated, **Then** it is refused with a typed compatibility error before anything runs.

---

### User Story 3 - Write a pipeline result into a composition safely (Priority: P2)

A composer applies a pipeline's outputs to tracks of the current composition over a bar region. Locked tracks are
refused, locked notes stay byte-identical, notes outside the region are untouched, and any failure leaves the
composition exactly as it was.

**Why this priority**: Locks and transactional changes are constitutional; the pipeline must not bypass them.

**Independent Test**: Apply a fixture pipeline to a composition with a locked note and a locked track; compare
before/after byte-for-byte outside the allowed changes; force a failure in the last output and verify the whole
composition is unchanged.

**Acceptance Scenarios**:

1. **Given** an output bound to a locked track, **When** applied, **Then** a typed lock error is returned and the composition is unchanged.
2. **Given** a locked note inside the region, **When** applied, **Then** that note is kept exactly and the other unlocked region notes are replaced.
3. **Given** two outputs where the second fails, **When** applied, **Then** the first output's changes are not kept either.

---

### User Story 4 - Bounded, explained failures (Priority: P2)

A composer (or a tool) submitting a malformed or oversized pipeline receives a typed error naming the stage and
the reason, never a crash, a hang or partial output.

**Independent Test**: A negative table of pipelines (empty, too many stages, unknown op, unknown or disabled
strategy, unknown/forward/duplicate layer reference, type mismatch, out-of-range parameter, note cap exceeded,
too many bars, bad schema/version, malformed JSON) each yields the documented error code.

**Acceptance Scenarios**:

1. **Given** each negative fixture, **When** validated or run, **Then** the documented error code is returned and no output is produced.

---

### Edge Cases

- A generate stage that returns zero notes: the layer is empty; later transforms on it are valid and produce empty layers; the provenance records 0 notes.
- A strategy returns a typed error: the pipeline fails with `pipeline.stage_failed` naming the stage and the strategy's error code.
- Transforms that push pitches outside 0..127: transposition/inversion fail with `pipeline.pitch_out_of_range` rather than clamping silently; an explicit `clamp_range` transform exists for octave folding into a range.
- Diminution that would produce notes shorter than one tick: refused with `pipeline.bad_param`.
- Follow stage with no harmony: chord-tone constraint falls back to the tonic triad of the key and the provenance says so.
- Merge of a pitched and a percussion layer: refused (typed compatibility).
- Region outside the composition's existing bars: allowed; notes are written at the requested bars.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST accept a declarative pipeline document (schema `midigenesis.pipeline`, version 1) with a seed, a bar region (start bar, bars), an ordered list of stages, each with a unique layer id, and an ordered list of outputs binding layers to track roles.
- **FR-002**: Stage operations MUST cover the five material families: generate (catalog strategy), motif transforms (transpose by semitones or scale degrees, invert about an axis, retrograde, augment, diminish, sequence), harmony (follow a source layer on chord tones; snap pitches to chord tones), rhythm (rhythm-from-one/pitches-from-another, quantize to a grid, groove template), arrangement (merge layers, double at an octave offset, clamp to a range by octave folding; the bar region itself is a pipeline field enforced on apply) and expression (velocity scale/offset, deterministic humanize, articulation).
- **FR-003**: Every layer MUST carry a type (pitched or percussion); the system MUST refuse, before running anything, any stage whose input types are incompatible with its operation and any generate stage whose requested role is not among the strategy's declared roles.
- **FR-004**: References MUST be to layers defined by earlier stages (no forward references, no cycles, no duplicates).
- **FR-005**: Running MUST be deterministic for a given document and seed; each generate or randomized stage MUST draw from a stream derived from the seed and the stage id only, so adding or removing an unrelated stage never changes other layers.
- **FR-006**: The result MUST include per-stage provenance: stage id, operation, strategy id and version (generate), resolved parameters, seed stream name, input layer ids, note counts in and out, and a fingerprint of the produced layer; plus a fingerprint of the whole result.
- **FR-007**: The system MUST enforce bounds with typed errors: at most 32 stages, 16 output bindings, 64 bars, 4096 notes per layer, 8 transforms per stage and 16 sequence repetitions.
- **FR-008**: Applying outputs to a composition MUST be transactional and lock-aware: outputs bind by role (first track of the role, or an explicit track id; a missing role creates a new track), locked tracks refused, locked notes and every note outside the region kept byte-identical, layer notes outside the region dropped or clipped at the region end, chords/sections/other tracks unchanged, and the composition unchanged on any error.
- **FR-009**: Errors MUST use stable codes in the `pipeline.` namespace and name the stage concerned.
- **FR-010**: Pipelines MUST be runnable from the command line on a document file, printing provenance and optionally writing a MIDI file, with no network access.
- **FR-011**: The feature MUST NOT change any existing strategy, catalog fixture, MCP golden or the 118-item round-1 baseline.

### Key Entities

- **Pipeline**: seed, region, stages, outputs; versioned schema.
- **Stage**: id (= layer id), operation, inputs, strategy/parameters or transform list.
- **Layer**: id, type (pitched/percussion), role, notes.
- **Stage record (provenance)**: what produced a layer and its fingerprint.
- **Output binding**: layer id to target track role (or track id) when applying to a composition.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the fixture pipelines produce identical results on repeated runs with the same seed, and every generate stage matches an independent direct strategy run.
- **SC-002**: All composition properties listed in the plan (identities, inverse pairs, order sensitivity, conditioning invariants, stream locality) hold on every fixture.
- **SC-003**: Every negative fixture (at least 15) returns its documented error code with no output and no composition change.
- **SC-004**: Applying a pipeline never alters a locked note, a locked track, or any event outside the region (byte comparison).
- **SC-005**: Existing catalog, baseline and studio regressions remain green with unchanged fixtures.

## Assumptions

- Autonomous defaults (not owner approvals): bounds in FR-007; percussion layers are those from drum/percussion roles; the follow operation picks the source's onsets on beats by default.
- Pipelines operate on note material only; tempo, meter, key and harmony come from the context (fixture or composition) and are never modified.
- No perceptual or quality claim is made about pipeline output; fingerprints are structural identities only.
- Out of scope: a graphical pipeline editor (MG-256 covers generator browsing), MCP exposure (src/mcp is not changed here) and MGL syntax for pipelines.
