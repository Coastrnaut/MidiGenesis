# Feature Specification: MG-160 MGL preview and dry run

**Feature Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` (spec directory `160-mg-160-mgl-preview-and-dry-run`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-160 MGL preview and dry run: Produce resource estimate, semantic diff and diagnostics without executing generation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No score mutation during preview; bounded compile time. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (offline core code).

- Q: What is the upper bound for generated notes? → A: Per active, unmuted engine cell: `32 × beats` of the cell (beats =
  sum over its bars of the meter numerator, i.e. 32 notes per notated beat: a 32nd-note grid in 4/4 with four voices). It is a
  documented heuristic bound, checked by tests against every fixture and 40 random plans; theme cells are counted exactly
  (tiling), patch-added notes are counted as their NOTE operations. `noteUpperBound` = engine bound + theme notes + NOTE ops.
  The preview is an error (`mgl.preview.too_large`) when `noteUpperBound` exceeds the compile limit (1,000,000 notes).
- Q: What does the semantic diff against a base composition contain? → A: Planned changes of kinds `section`
  (added/removed/changed label, start, bars, type, energy, tension), `track` (added/removed/changed role, channel, program,
  engine), `chords` (number of chord events that differ from the base, computed from the realized harmony),
  `regenerate` (every active engine cell, with track, section, ticks and engine) and `retile` (every active theme cell), and
  `retain` for locked base tracks. Lock conflicts and a different time map are reported with the compile's codes
  (`mgl.compile.locked_track`, `locked_section`, `locked_chord`, `timeline_mismatch`) as errors (the compile would refuse).
- Q: How does the transaction dry run work without generating? → A: The same operation rules as `applyTransaction` run on a
  copy with generation replaced by region bookkeeping: the plan edits, chord revisions (no generation needed), track
  adjustments and all checks (revision, names, ranges, sections, locks, plan validity, time map) are performed; regenerate and
  re-tile record `regenerate`/`retile` changes for the affected track and tick range instead of compiling. The verdict
  (ok or the same error code at the same `/ops/i`) equals the real apply; the input project is a const reference.
- Q: How are "no mutation" and "no generation" demonstrated? → A: Inputs are const in the API; tests compare canonical JSON
  of plan and composition before and after, and pass a generator registry whose strategies count invocations (must stay 0).
  The transaction dry run never reaches the compiler (generation is replaced by bookkeeping by construction); its tests check that
  regenerate/re-tile dry runs leave every note unchanged and record the expected regions.
- Q: What is "bounded compile time" here? → A: Preview work is linear in plan size (bars, tracks, harmony bars, theme notes,
  patch ops) and independent of generated content; tests assert a 2,000-bar plan with 8 tracks previews in < 1 s (Debug), and
  `too_large` is reported before any compile. Deterministic, no clock values in reports.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Preview a plan before compiling it (Priority: P1)

Before spending time on generation, a composer or an assistant asks what compiling a plan would do: all diagnostics,
how big the result will be (bars, duration, tracks, active cells, chords, exact theme notes, an upper bound for generated
notes), which cells each engine would generate, and whether the compile fits the limits — without running any generator.

**Why this priority**: The scope is "resource estimate and diagnostics without executing generation".

**Independent Test**: Preview fixture plans with a generator registry that counts calls; the counter stays zero; the
estimate equals hand-computed values; invalid plans give the same error codes as compiling.

**Acceptance Scenarios**:

1. **Given** a valid plan, **When** previewed, **Then** the report lists bars, ticks, seconds, tracks, sections, active/muted/engine/theme cells, chords, exact theme note count, patch operation count and an upper bound of generated notes, and no generator runs.
2. **Given** an invalid plan, **When** previewed, **Then** the report carries the same error codes a compile would report and is marked not ok.

---

### User Story 2 - Semantic diff against the current composition (Priority: P1)

When a plan is previewed against an existing composition, the report says what would change: sections and tracks added,
removed or changed, chords that would change, cells that would be regenerated, and which locks would block the compile.
The composition is never modified.

**Why this priority**: Acceptance "no score mutation during preview".

**Independent Test**: Preview edited plans against a compiled project; compare changes with expectations; compare the
composition before and after byte for byte; lock conflicts give the compile's lock codes.

---

### User Story 3 - Dry-run a patch transaction (Priority: P1)

Before applying a patch (MG-159), the user sees whether it would be accepted (revision, names, ranges, locks), which
regions would be regenerated or re-tiled, which chords change and which plan fields change — without generating notes and
without changing the project.

**Why this priority**: Dry run in scope; shares the transaction rules.

**Independent Test**: Dry-run every transaction used in MG-159 tests: the verdict equals the real apply's verdict (same
error code and operation), the project is byte-identical afterwards, and no generator runs.

---

### User Story 4 - Bounded time (Priority: P2)

Preview time grows only with the plan size, never with the amount of music to generate, and a preview can be refused early
when the estimated compile would exceed the limits.

**Why this priority**: Acceptance "bounded compile time".

**Independent Test**: Preview the largest fixture plans and a synthetic 2,000-bar plan within a fixed time budget; plans
whose upper bound exceeds the note limit are reported before any compile.

### Edge Cases

- Plans without sections, tracks or harmony; tracks without engines; muted override cells; locked base material.
- Base composition with another time map.
- Transactions that are stale, empty, or fail at a later operation.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A plan preview MUST run every static stage of the compiler (validation, timeline, arrangement, harmony, motifs) and no generator.
- **FR-002**: The preview MUST report a resource estimate with exact counts where they are known without generation and a documented upper bound for generated notes.
- **FR-003**: With a base composition the preview MUST report a semantic diff and the lock conflicts the compile would refuse, using the compile's codes.
- **FR-004**: A transaction dry run MUST reach the same verdict as applying it, report affected regions, chord changes and plan changes, and generate nothing.
- **FR-005**: Neither preview kind may modify its inputs.
- **FR-006**: Preview time MUST be bounded by plan size; estimates above the compile limits MUST be reported as errors before compiling.
- **FR-007**: Offline, deterministic, no I/O; available in the core-only build. Existing fixtures and historical gates unchanged.

### Key Entities

- **Resource estimate**: counts, durations, upper bounds and a within-limits verdict.
- **Planned change**: kind (regenerate, re-tile, chords, track, section), track/section, tick range, engine, plan path.
- **Preview report**: ok, diagnostics, estimate, planned changes, plan diff paths.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Zero generator invocations across all preview and dry-run tests.
- **SC-002**: Inputs byte-identical after 100% of previews and dry runs.
- **SC-003**: Estimates equal hand-computed values for the fixtures; the upper bound is never below the actual compiled note count of generated cells for the fixtures and 40 random plans.
- **SC-004**: Dry-run verdicts equal apply verdicts for 100% of the MG-159 scenarios and 60 random transactions.
- **SC-005**: A 2,000-bar plan previews in under 1 second (Debug).
- **SC-006**: All historical tests remain green in Debug, Release and core-only builds.

## Assumptions

- Builds on MG-157 (compiler stages), MG-159 (transaction rules).
- Non-goals: estimating wall-clock compile time, audio rendering cost, user interface.
