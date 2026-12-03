# Feature Specification: MG-636 Engine robustness per section

**Feature Branch**: `feat/mg-636-engine-robustness` (spec directory `636-mg-636-engine-robustness-per-section`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-636 Engine robustness per section: Add a per-section engine fallback with an announced note and list minimum section bars and register minimums in the engine catalogue (research EP-15). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: A full-song compile never fails because of one short section; the catalogue lists the limits; every fallback is announced. Preserve existing functionality and approved Round 4 decisions."

## Background

The research lead's engine cookbook (docs/lab/engine-cookbook.md, finding 3) swept 10,926 whole-song generations and
saw 221 failures. Algorithmic form engines (`af_*`) need sections of at least 5 bars and failed on short intros;
several search and voicing engines (`cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`,
`cnf_fugal_exposition`, `expect_phrase_arch`) hit their limits in some sections; accompaniment and groove engines
refuse registers narrower than 24 semitones (docs/lab/songs2/NOTES.md). Today one failing section aborts the whole
song: the MGL compiler reports `mgl.compile.engine_failed` and produces nothing, and `midigenesis generate` stops with
the engine error. The engineering plan (docs/lab/engineering-plan.md, EP-15, folding proposal R5-G) asks for a
per-section fallback with an announced note and for the minimum section length and minimum register of every engine
to be listed in the catalogue, so that an AI or a person can choose engines that fit before compiling.

**Predecessor divergence**: MG-635 (genre presets) is the plan's predecessor; it is merged into main but not yet
recorded in the ledger. This feature does not depend on its content: the new profiles simply become part of the songs
that must keep compiling byte-identically.

## Clarifications

### Session 2026-12-03

Answered autonomously with documented, reversible defaults (Round 5 rule); no owner blocker exists (no spend, no
credentials, no release, no destructive operation).

- Q: Is the fallback on by default, or must callers opt in? → A: On by default for the MGL compile and the song
  engine (the acceptance says a full-song compile never fails for one short section); callers opt out with a compile
  option that restores the old error. Reversible by flipping the default.
- Q: How loud is a fallback announcement? → A: A warning diagnostic (not a note, not an error): it is shown by every
  surface that shows compile warnings (CLI, MCP, studio, workspace) and keeps the exit code successful.
- Q: Which engine replaces a failing one? → A: A fixed, documented per-role chain of two catalogue engines chosen by
  a stated rule (FR-011): first a conventional engine of the role measured to work at 1 bar, then a last-resort engine
  measured to work at 1 bar and with a register of at most 2 semitones, so a narrow register cannot defeat the whole
  chain; roles without engines of their own borrow melodic or chordal engines. The chain is listed on the limits page
  and a test enforces registration, the 1-bar limit and the narrow-register last resort. The requested engine is
  never retried.
- Q: Which paths get the fallback? → A: The MGL compiler (shared by CLI, MCP, workspace and studio) and the song
  engine (`generate`). Single-engine tools (preview, pipeline, evolution, regenerate, catalog) keep reporting the
  engine's own error, because there is no song to save there.
- Q: What is persisted about a fallback? → A: Nothing new: the track keeps its requested engine; the source map entry
  of the cell names the fallback engine that wrote the notes (`origin`), and the warning travels with the compile
  diagnostics wherever they are already stored. No schema or project format change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A full song survives one short section (Priority: P1)

An AI (in-app Claude or Qwen, or Claude Code over MCP/CLI) or a person writes a full-song plan whose 2-bar intro uses
an engine that needs at least 5 bars. Instead of losing the whole song, the compile completes: the failing section is
written by a documented fallback engine for the same role, and the compile output states exactly what happened.

**Why this priority**: This is the failure the research sweep measured; a single short section currently discards the
whole song and forces a repair round trip (and, with a provider, spends budget again).

**Independent Test**: Compile a plan whose short section makes the requested engine fail; the compile succeeds, every
other section is unchanged compared with the same plan where the short section is long enough, and a fallback
diagnostic names the section, track, requested engine, fallback engine and the engine's own reason.

**Acceptance Scenarios**:

1. **Given** a plan with an `af_*` engine on a track and a 2-bar intro, **When** it is compiled, **Then** the compile
   succeeds, the intro of that track holds notes from the fallback engine, and a warning names INTRO, the track, the
   `af_*` engine, the fallback engine and the original error code and message.
2. **Given** the same plan compiled twice with the same seed, **When** the outputs are compared, **Then** they are
   identical (the fallback is deterministic).
3. **Given** a song request to `midigenesis generate` with an engine override that fails in one section, **When** it
   is generated, **Then** the song is written, and the compose report announces the fallback for that section.
4. **Given** a plan whose engine fails in a section and whose fallback engines also fail (for example a register far
   too narrow), **When** it is compiled, **Then** the compile still succeeds, that cell is left silent, and the
   warning says no fallback could write the section and why.

---

### User Story 2 - The catalogue lists each engine's limits (Priority: P1)

Before choosing engines, an AI or a person reads the engine catalogue and sees, for every engine, the minimum section
length (bars) and the minimum register span (semitones) at which it was measured to work, with the measuring method.

**Why this priority**: Prevention is cheaper than fallback; the research asks for these limits in the catalogue.

**Independent Test**: Read the generated engine-limits page and the `catalog ID` output for an `af_*` engine and for an
accompaniment engine; the numbers match a fresh measurement by the built tool, and the freshness check fails if the
page is stale.

**Acceptance Scenarios**:

1. **Given** the built catalogue tool, **When** the limits report is regenerated, **Then** it lists every registered
   engine with its minimum bars and minimum register span and the measurement method, and the committed page equals
   the regenerated page.
2. **Given** `midigenesis catalog af_...`, **When** it is run, **Then** it prints the engine's minimum section bars and
   minimum register span lines.
3. **Given** an engine whose measured minimum bars is N > 1, **When** it is run with N-1 bars on the probe input,
   **Then** it fails, and with N bars it succeeds (the limit is measured, not guessed).

---

### User Story 3 - Strict compiles stay available (Priority: P2)

A caller that must know about every engine refusal (a test, a benchmark arm that measures raw plan validity) can turn
the fallback off and get the previous failing behaviour.

**Why this priority**: Preserves existing contracts and lets measurements of plan quality stay honest.

**Independent Test**: Compile a failing plan with the fallback disabled; the compile fails with
`mgl.compile.engine_failed` exactly as before.

**Acceptance Scenarios**:

1. **Given** compile options with the engine fallback disabled, **When** a plan whose engine fails is compiled,
   **Then** the result is an error `mgl.compile.engine_failed` and no composition.

### Edge Cases

- The engine fails in every section of a track: each cell falls back and each is announced separately (one warning
  per cell); the compile succeeds.
- The fallback engine is the same as the requested engine: it is skipped (never retried with the same input).
- A custom registry (tests) without the fallback engines: the cell is left silent with an announced warning.
- Theme and phrase cells, muted cells and PATCH directives are untouched (they do not run engines).
- Locked base tracks and locked notes keep their existing merge behaviour; a fallback never writes into a locked track
  (locked tracks are copied from the base after generation, as today).
- The fallback output is still bounded by the note limit and clipped to the section like any engine cell.
- Drum roles: the fallback is a drum engine; pitched roles get a pitched engine.
- Many fallbacks: the number of fallback warnings is bounded by the number of cells; diagnostics stay bounded by the
  existing diagnostic cap.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When an engine fails for one track in one section during an MGL compile, the compiler MUST try the
  role's documented fallback engines in order with the same section, register, energy and parameters that the
  fallback accepts, and use the first that succeeds for that cell.
- **FR-002**: Every fallback MUST be announced by a warning diagnostic `mgl.compile.engine_fallback` naming the
  section, the track, the requested engine, the fallback engine (or "none"), and the requested engine's error code
  and message; its path MUST point at the track. The announcement text is one shared wording used by both the MGL
  warning and the song-engine report: "engine <requested> failed for track <track> in section <section> ([<code>]
  <message>); section written by fallback engine <fallback>", or, when none succeeded, "...; no fallback engine could
  write the section (<attempt>: [<code>] <message>; ...), so it is left silent".
- **FR-003**: If no fallback engine succeeds, the cell MUST be left silent and announced with the same code, stating
  that no fallback could write the section and listing each attempt's reason.
- **FR-004**: The song engine (`generate`) MUST apply the same fallback rule per role and section and announce each
  fallback in its compose report notes with the same wording as FR-002 (the command line prints each as a
  `fallback: <announcement>` line); the report's engine map keeps the requested engine.
- **FR-005**: Songs and plans that compile today MUST produce byte-identical output (the fallback runs only where the
  compile used to fail; random streams of other cells are unchanged).
- **FR-006**: Compile options MUST allow disabling the fallback, restoring the previous `mgl.compile.engine_failed`
  error behaviour.
- **FR-007**: The fallback MUST be deterministic for a given plan, seed and registry.
- **FR-008**: The engine catalogue MUST provide, for every registered engine, a measured minimum section length in bars
  and a measured minimum register span in semitones, computed from the engines by a documented probe method.
- **FR-009**: A generated catalogue page MUST list these limits for every engine with the method and the fallback
  chain per role; a freshness test MUST fail when the page differs from a fresh measurement.
- **FR-010**: `midigenesis catalog ID` MUST print the engine's minimum section bars and minimum register span.
- **FR-011**: Each role's fallback chain MUST follow this selection rule: (1) every chain engine is registered and
  measured to work at 1 bar; (2) the first engine is a conventional engine of the role (or, for a role with no engines
  of its own, a melodic or chordal one); (3) the last engine is measured to work with a register span of at most 2
  semitones. A test MUST enforce (1) and (3) for every role; the chosen chains and their measured limits are recorded
  on the limits page and in research R7.
- **FR-012**: The source map entry of a fallback cell MUST name the engine that actually wrote the notes; the track's
  engine field keeps the requested engine.
- **FR-013**: Single-engine tools (preview, pipeline, evolution, regenerate, catalog fixture runs) keep reporting the
  engine's own error unchanged.

### Non-Functional Requirements

- **NFR-001**: All logic stays in the Qt-free, network-free core.
- **NFR-002**: Measuring the whole catalogue's limits completes within the test timeout (target under 5 minutes on
  the developer build host); measuring one engine for `catalog ID` stays interactive (target under 2 seconds).
- **NFR-003**: No provider contact, no new persistence format; existing fixture hashes in docs/catalog/fixtures.json
  stay unchanged.
- **NFR-004**: Announcements contain only plan-level names (section, track, engine ids) and engine error text; no
  user data, paths, prompts or credentials.
- **NFR-005**: No new UI is added; announcements appear in the existing diagnostics surfaces (CLI output, MCP results,
  studio diagnostics list), which are already keyboard accessible.
- **NFR-007**: Evidence for the feature is kept under `.autonomy/evidence/MG-636/`: the red-phase test log written
  before implementation, the build logs, the targeted test logs (engine robustness check and compiler tests), the
  Release regression logs, the Qt-free core build and test logs, an acceptance demonstration log and the source
  revision the logs were captured at.
- **NFR-006**: Locks and revisions are unaffected: locked base tracks, notes and sections are merged after generation
  exactly as today, and the compile result is committed through the existing durable workspace path.

### Non-Goals

- Changing any engine's algorithm or making engines accept shorter sections.
- Changing registers automatically (the requested register is respected; only the engine changes).
- Pre-emptively avoiding engines below their minimum (the fallback reacts to actual failures only, preserving output).
- New MCP tools or MGL grammar.

### Error States

- `mgl.compile.engine_fallback` (warning): a section was written by a fallback engine or left silent.
- `mgl.compile.engine_failed` (error): only when the fallback is disabled.
- Song engine: announced report notes; the song fails only for non-engine errors as today.

### Key Entities

- **Engine limits**: per engine id, the probed role, minimum section bars, minimum register span, and the probe's
  failure reasons below each limit.
- **Fallback chain**: per role, an ordered list of catalogue engines used when the requested engine fails.
- **Fallback announcement**: section, track, requested engine, fallback engine or none, reason.

### Data Ownership

Engine limits are derived data owned by the core catalogue (measured, never hand-edited); the generated page is owned
by the catalogue tool. Fallback announcements belong to the compile result and the compose report; they are not
persisted separately (callers that persist diagnostics keep them as today).

## Success Criteria *(mandatory)*

- **SC-001**: A full-song plan with one section too short for its engine compiles in 100% of the tested cases
  (all `af_*` engines on a 2-bar section), and each produces exactly one fallback warning per failing cell.
- **SC-002**: 100% of registered engines appear on the limits page with both limits; the freshness test passes.
- **SC-003**: Every fixture and golden test that passed before passes unchanged (zero fixture hash changes).
- **SC-004**: 0 silent fallbacks: every cell whose notes come from a fallback has a matching warning.

## Assumptions

- The probe input is the catalogue fixture (D minor, 128 BPM, 4/4, i-VI-III-VII, seed 2026) varied in bars (1..8) and
  register span; limits are measured on that input and may differ in other contexts (documented as a limitation).
- The fallback chain per role uses simple, robust catalogue engines chosen from the measurement (minimum 1 bar and the
  smallest register span for the role).
- Warnings do not change the CLI exit code (warnings already map to success).
