# Feature Specification: MG-187 Generator tools

**Feature Branch**: `worktree-agent-a1868057dddcdd166` (spec directory `187-mg-187-generator-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-187 Generator tools: Expose registered generators via discover/run APIs with named typed convenience tools. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Every existing strategy reachable; parameter validation and provenance. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tool names, classes and capabilities? → A: `generator.describe` and `generator.run` (read_only,
  `catalog.read`); convenience tools `generator.melody` (role lead), `generator.bass` (bass), `generator.drums` (drums,
  percussion), `generator.chords` (chords, piano, pad, strings), `generator.arpeggio` (arpeggio) (read_only, `catalog.read`);
  `generator.apply` (candidate_write, `candidate.write` + `score.read`). Discovery is MG-186 `engines.search`.
- Q: What context arguments does a run take and what are their defaults and bounds? → A: `seed` (integer 0..2^53-1,
  required), `key` {`tonic` pitch-class name, `scale` registered scale name} (default C major), `meter` numerator 1..32 /
  denominator 1|2|4|8|16|32 (default 4/4), `bpm` 20..400 (default 120), `start_bar` 1..1000 (default 1), `bars` 1..64
  (default 8), `chords` up to 64 items, one per bar, cycled (chord symbol or roman numeral; default the key's tonic triad), `low`
  / `high` 0..127 (defaults by role as in the catalog fixture: drums 27..87, bass 28..60, chords/piano/pad/strings 48..84,
  arpeggio 55..91, otherwise 60..91), `role` (default the strategy's first role), `params` up to 32 {`name`, `value`}.
- Q: How is "every existing strategy reachable" demonstrated? → A: A test iterates the whole registry and runs each strategy via
  `generator.run` with the catalog fixture context (key D minor, 128 BPM, 4/4, chords `i VI III VII` as roman numerals, 8 bars,
  role range defaults, seed 2026) and compares the returned fingerprint with the registry run and with
  `gen::catalogFingerprint`. Bars per chord is fixed at one (the catalog convention).
- Q: What bounds apply to results? → A: At most 3 000 notes per run (`mcp.generator.too_many_notes` otherwise; reduce bars) and
  256 KiB per result (MG-186 guard). Notes are reported as start, duration, end, 1-based bar, tick in bar, pitch, velocity.
- Q: How does apply choose the strategy for the region, and what if a section override selects another engine? → A: The
  transaction is `adjust_track {engine}` followed by `regenerate_phrase {section | from..to, seed}` on the same track. Because
  a section-specific engine override would make the regeneration use another strategy, the tool refuses
  (`mcp.generator.section_override`) when any bar of the region lies in a section whose override names an engine. The track's
  plan parameters are kept; if they do not fit the new strategy the transaction refuses with its typed reason.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Try any registered strategy and see exactly what it produced (Priority: P1)

Claude, helping a user, picks a generation strategy (found with engine search, MG-186), reads its description and parameter
ranges, and runs it over a stated musical context (key, meter, tempo, chords, bars, register, seed, parameters). It receives the
generated notes plus a provenance record: which strategy and version, the seed, every parameter value actually used (defaults
filled in), the method's documented origin and a fingerprint of the result, so the same request can be repeated and audited.

**Why this priority**: "Every existing strategy reachable" is the acceptance; the registry is the composition engine room and
the model must be able to use all of it without bespoke tools per strategy.

**Independent Test**: For every registered strategy, run it through the tool over the catalog fixture context and compare the
result fingerprint with running the strategy directly; repeat a run to show identical output for the same seed.

**Acceptance Scenarios**:

1. **Given** any registered strategy id, **When** it is described, **Then** its name, version, category, roles, description,
   method origin and every parameter (name, minimum, maximum, default, description) are returned.
2. **Given** any registered strategy and a valid context, **When** it is run, **Then** notes are returned with a provenance record
   whose fingerprint equals that of the strategy run directly with the same inputs and seed.
3. **Given** the same request twice, **Then** the notes and provenance are identical; a different seed may change them.

---

### User Story 2 - Parameters are validated before anything runs (Priority: P1)

Wrong parameter names, values outside the strategy's documented range, malformed chords, unknown scales or impossible registers
are refused with a typed reason naming the offending argument; nothing is generated.

**Why this priority**: "Parameter validation" is the acceptance; models frequently guess parameter names.

**Independent Test**: Submit unknown parameters, out-of-range values, duplicate parameters, bad chord symbols, unknown scales,
`low >= high`, oversized requests; each is refused with the documented code.

**Acceptance Scenarios**:

1. **Given** a parameter the strategy does not declare, **Then** the run is refused (`unknown parameter`) naming it.
2. **Given** a value outside the declared range, **Then** the run is refused (`parameter out of range`) with the range.
3. **Given** structurally invalid arguments (wrong types, too many items, unknown fields), **Then** schema validation refuses them
   before any handler runs.

---

### User Story 3 - Typed convenience tools for common parts (Priority: P2)

For the most common parts (melody, bass, drums, chords, arpeggio) there are named tools whose strategy choice is a closed list of
the strategies serving that part, with a sensible default, so a model can ask for "a bass line" without knowing ids.

**Independent Test**: Each convenience tool lists only strategies serving its part, runs its default, and gives the same result as
the generic run for the same strategy and inputs.

**Acceptance Scenarios**:

1. **Given** the bass convenience tool without a strategy, **Then** its documented default bass strategy runs.
2. **Given** a strategy id that does not serve the part, **Then** schema validation refuses it.

---

### User Story 4 - Apply a strategy to a project as a candidate (Priority: P1)

Claude asks to regenerate bars of a track in an opened project with a chosen strategy and seed. The result is stored as a
temporary candidate (MG-185) — never written to the project or to disk — produced by the transactional change mechanism, so
locked tracks, sections and notes and the base revision are respected.

**Independent Test**: Apply a strategy to a track region; inspect the candidate (MG-186) and confirm the project is unchanged.
Repeat on a locked track and with a stale revision: both refused, no candidate stored.

**Acceptance Scenarios**:

1. **Given** an opened project at revision R and an unlocked track, **When** a strategy is applied to bars a..b with seed S,
   **Then** a candidate is stored whose track uses the strategy and whose notes outside a..b are unchanged; provenance reports
   strategy, version, seed and region.
2. **Given** a locked track, a locked overlapping section or a revision other than R, **Then** the request is refused with the
   transaction's typed reason and no candidate is stored.
3. **Given** the track plays a different section-specific strategy in the region, **Then** the request is refused rather than
   reporting a strategy that was not used.

### Edge Cases

- Unknown strategy id; disabled strategy; strategy that fails on the given context (typed error, no partial result).
- More notes than the result bound (refused with a request to reduce bars), bars beyond the bound (schema).
- No chords given: the tonic chord of the key is used for every bar.
- Chord items may be chord symbols ("Dm7") or roman numerals relative to the key ("ii7"); invalid ones are refused with their index.
- Region outside the plan's sections, track not playing in a section, project not open, unknown session/candidate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST offer a describe tool returning, for any registered strategy, its catalog record including every
  parameter's name, range, default and description, and the method origin text.
- **FR-002**: The server MUST offer a generic run tool that runs any registered, enabled strategy over a caller-stated context and
  returns the notes; every registered strategy MUST be runnable through it.
- **FR-003**: Parameters MUST be validated against the strategy's declaration (known name, value within range, no duplicates);
  context arguments MUST be validated (key, scale, meter, tempo, chords, register, bars); refusals are typed and name the argument.
- **FR-004**: Every run result MUST carry provenance: strategy id, version, category, seed, random substream name, full parameter
  set used (defaults included), method origin, context summary and a deterministic fingerprint of the notes.
- **FR-005**: Runs MUST be deterministic for identical inputs and bounded in bars, notes and result size.
- **FR-006**: Convenience tools for melody, bass, drums, chords and arpeggio MUST restrict strategy choice to strategies serving the
  part, have a documented default, and behave exactly like the generic run.
- **FR-007**: An apply tool MUST create a workspace candidate for a track region (section or bar range) using the strategy and an
  explicit seed only through the transactional change mechanism, enforcing locks and the base revision, never changing the
  project or writing to disk.
- **FR-008**: Preview tools MUST be read-only; the apply tool MUST be classified as a candidate write; no tool has shell, file,
  network or process capability.

### Key Entities

- **Generation context**: key (tonic, scale), meter, tempo, chords per bar, start bar, bars, register, role, seed, parameters.
- **Provenance record**: strategy, version, category, seed, substream, parameters used, origin, context summary, fingerprint.
- **Apply request**: session, project, optional base candidate, base revision, track, region, strategy, seed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of registered strategies run through the generic tool with a fingerprint equal to the direct run (catalog
  fixture context, seed 2026).
- **SC-002**: 100% of at least 10 invalid-parameter and invalid-context cases are refused with the documented code; no notes are
  returned for any of them.
- **SC-003**: Two identical requests give byte-identical results; every result is at most 256 KiB.
- **SC-004**: Apply creates a candidate with the project revision unchanged; locked-track and stale-revision requests are refused
  100% of the time with no candidate stored; existing tests stay green in Debug, Release and core-only builds.

## Non-goals

- No new strategies or strategy changes; no saving candidates to projects (approval flow, MG-194); no per-parameter overrides in
  the apply path (the plan's track parameters are used); harmony and melody specific tools are MG-188/MG-189.

## Assumptions

- MG-183..MG-186 exist; the generator registry validates parameters and confines output to the requested span and register.
