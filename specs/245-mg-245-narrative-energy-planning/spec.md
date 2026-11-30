# Feature Specification: MG-245 Narrative energy planning

**Feature Branch**: `worktree-agent-a34c28bbf27cd9294` (spec directory `245-mg-245-narrative-energy-planning`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-245 Narrative energy planning: Implement piecewise tension/energy targets, density staging, delayed climax, multiple climaxes and controlled release. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five arrangement strategies with target curve comparisons. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found.

- Q: Which musical dimensions does "energy" (the scope's "tension/energy targets") use? → A: Density, dynamics and register only, combined as the per-bar mean E = (D + V + R) / 3. Harmonic or tonal tension is explicitly outside this model (other features describe tonal tension separately); harmony never drives pitch choice here.
- Q: How is the realised curve compared with the target? → A: Bar by bar: each component must equal its quantised realisation exactly (onsets, velocity, highest rank), and |E_b - target_b| must be within the stated bound (1 / N + 1 / 160 + 1 / (2 (P - 1))) / 3. The test recomputes E from the notes and reproduces the target with the same seeded choices.
- Q: How are the seeded choices drawn and in what order? → A: Each strategy first draws its curve parameters from the stream (piecewise levels four times from {0.2, 0.4, 0.6, 0.8}; stages S from {3, 4}; peak x_p from {0.75, 0.8, 0.85}; peak count m from {2, 3}; release start x_r from {0.25, 0.4, 0.5}), then draws the non-top pitches bar by bar; so the target is reproducible from the same stream.
- Q: How are pitches chosen within a bar? → A: The first onset sits on the target highest rank; every other onset draws a rank uniformly in [max(0, top - 4), top]; onsets are evenly spaced (slot floor(j N / k)) and legato to the next onset or the bar end; all notes in a bar share the bar velocity.
- Q: Why at least four bars? → A: Four bars are the smallest span in which the plans can show a rise and a fall (or two stages); fewer bars fail with `energy.infeasible`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An exact energy model read from the notes (Priority: P1)

A composer wants "energy" to mean one stated, checkable quantity: per bar, the mean of note density, dynamics and
register, each read directly from the notes. Harmony is not part of this energy model.

**Why this priority**: Every target-curve comparison depends on a model that anyone can recompute from the notes.

**Independent Test**: The energy of each bar is recomputed from the notes and compared with the target.

**Acceptance Scenarios** (N = half beats per bar; P = scale pitches in the register; rank = position among them):

1. **Given** a bar, **When** its energy is read, **Then** E = (D + V + R) / 3 with D = onsets / N, V = (velocity - 40) / 80 (one velocity per bar), R = highest rank / (P - 1).
2. **Given** component targets t in [0, 1], **When** a bar is realised, **Then** it has clamp(round(t_D N), 1, N) evenly spaced onsets (onset j at slot floor(j N / k)), velocity 40 + round(80 t_V) and highest rank round(t_R (P - 1)), and |E - (t_D + t_V + t_R) / 3| <= (1 / N + 1 / 160 + 1 / (2 (P - 1))) / 3.

### User Story 2 - Five planned energy curves (Priority: P1)

The composer wants five arrangement plans whose per-bar targets follow a declared, seeded parameterisation, with the
realised energy compared to the target bar by bar (x_b = (b + 1/2) / K for K bars; all components equal unless stated).

**Acceptance Scenarios**:

1. **Given** `ne_piecewise_target`, **Then** the target is piecewise linear through (0, y0), (1/3, y1), (2/3, y2), (1, y3) with each y drawn from {0.2, 0.4, 0.6, 0.8}.
2. **Given** `ne_density_staging`, **Then** with S in {3, 4} equal stages the density target in bar b is (floor(b S / K) + 1) / S while dynamics and register targets stay 0.5.
3. **Given** `ne_delayed_climax`, **Then** the target rises linearly from 0.2 to 1.0 at x_p in {0.75, 0.8, 0.85} and falls linearly to 0.3 at x = 1; the realised peak bar lies at or after 3/5 of the span, energy rises to it and falls after it.
4. **Given** `ne_multiple_climaxes`, **Then** with m in {2, 3} peaks the target is max(0.3, max_i(0.8 + 0.2 i / (m - 1) - m |x - (i + 1/2) / m|)): at least two local maxima, each later peak higher.
5. **Given** `ne_controlled_release`, **Then** the target holds 0.9 until x_r in {0.25, 0.4, 0.5} and falls linearly to 0.1 at x = 1: energy starts >= 0.85, never rises and ends <= 0.25.

In every case each bar's onsets, velocity and highest rank equal the realisation of its target exactly, and the realised energy is within the bound of User Story 1.

### User Story 3 - Explicit failures, provenance, history (Priority: P1)

1. **Given** fewer than four bars, a register narrower than 12 semitones or more than 8192 half-beat steps, **When** a strategy runs, **Then** it fails with a typed error; an unknown id fails with a typed error.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and the catalog grows from 255 to 260.

### Edge Cases

- A target near 0 still yields one onset per bar (density is clamped to at least one onset).
- Notes other than the highest are seeded ranks within four ranks below it; harmony is not used for pitch choice and context chords (locked or not) are only read.
- Curves are evaluated at bar centres, so short spans sample peaks coarsely; shape checks are stated on the sampled curve.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the energy model and its realisation (onsets, velocity, highest rank, bound), bar positions, piecewise-linear interpolation and the per-strategy target curves with their seeded choices.
- **FR-002 `ne_piecewise_target`** .. **FR-006 `ne_controlled_release`**: as in User Story 2, scenarios 1-5.
- **FR-007 (common)**: category `energy`, role Lead, version 1; monophonic, legato within each bar and covering the span, diatonic, inside register, one velocity per bar in 40-120; deterministic per seed; work bounded by bars x N.
- **FR-008**: Typed errors `energy.infeasible`, `energy.budget`, `energy.unknown_strategy`.
- **FR-009**: Each strategy's property (target match plus even onsets) fails for the other four and for `riser_build`, `contour_arch`, `expect_phrase_arch`, `rg_alternating_density`, `drums_ambient_pulse` and `pad_evolving_sparse` on at least one seed and context.
- **FR-010**: Energy is modelled only through density, dynamics, register and section-level planning; no harmonic tension between chord and melody drives note choice and no interactive curve editing is provided; 118 baseline fingerprints and earlier fixtures unchanged; catalog 255 -> 260; the core stays free of the UI toolkit; no network.

### Key Entities

- **Component targets**: density, dynamics, register in [0, 1] per bar.
- **Bar energy**: onsets, velocity, highest rank and E read from the notes.

## Success Criteria *(mandatory)*

- **SC-001**: Realisation arithmetic, the bound (over a sweep of 1001 targets for several N and P) and every target curve's declared parameterisation and shape hold (100%).
- **SC-002**: For 5 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each target match hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-009 holds.
- **SC-003**: Typed failures (100%); catalog 255 -> 260 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- The energy model is a stated proxy for arrangement intensity; it is not a model of perceived tension or emotion.
- Non-goals: tonal tension models, interactive or user-drawn curves, tempo changes, multi-track arrangement, any network access.
