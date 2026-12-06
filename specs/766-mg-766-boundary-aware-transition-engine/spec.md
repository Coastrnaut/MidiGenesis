# Feature Specification: Boundary-aware transition engine

**Feature Branch**: `spec/mg-766-boundary-engine`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-766 (R6-201), preamble S1. Boundary-aware transition engine. Why: theme T7 (Plan-field realisation and seams); informs paper reasons C02-R3, C17-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: transitions can respond to section boundaries without seeing the measures that judge them (C02-R3, C17-R3). Acceptance scenarios: Mode is opt-in and deterministic per seed; songs with the mode off keep their hashes; no call from the engine to a held-out measure. Failure that must be detectable: The mode changes output when off, or the engine reads a held-out measure."

**Ledger scope**: The transition engine family uses the R6-013 position-in-form cue to shape fills and pickups into section boundaries, as an opt-in, deterministic mode selected by the same `--engine-mode boundary-aware` flag that R6-200 adds to `studio reproduce` and `midigenesis mgl compile`; it may not call the R6-014 seam metric functions or the cadence classifier (held-out measures for E17). Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_boundary_transitions|cli\.r6_engine_mode_transition)"` passes. Predecessors MG-673, MG-756, MG-760. Merge order (research condition C2): this feature's code merges to main only after MG-885 and MG-760.

## Clarifications

### Session 2026-12-06

- Q: Is the boundary-aware transition mode on by default? → A: Opt-in until E17 reports (FR-001).
- Q: Does this feature cover one engine family only? → A: Yes; the melody family is a separate feature (MG-760); this feature shapes transition-category engines only (FR-002, Assumptions).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-013).
- Q: Does a transition engine on a lead track get the MG-760 closing tone or the pickup? → A: The pickup; the melody close is skipped for transition-category cells, since a tonic held to the boundary contradicts a pickup into the next section (FR-007; reversible lead decision 2026-12-06).
- Q: Can the seam metrics this mode fixes by its own rules show that it works? → A: No. `seam.closing_tonic`, `seam.closing_long_note` and `seam.density_step` are `by_construction` for the MG-766 arm and never evidence; the step's rule set shares no id with the E29 guard set (FR-010, FR-011; MG-756 red team M2, M3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Transitions lead into the next section (Priority: P1)

An experiment runner (or a person composing with MGL) compiles a song whose tracks use transition engines (the registry's `transition` category: `tr_pivot_bridge`, `tr_rhythmic_thinning`, `tr_motif_pickup`, `tr_drum_fill`, `tr_dropout`, `tr_register_sweep`, `tr_energy_ramp`, `riser_build`) with the boundary-aware engine mode. Before every section boundary, a pitched transition ends with a pickup: its last note is an approach tone (the nearest scale tone above or below the arrival root) held up to the boundary; a drum or percussion transition ends with a fill whose loudness never drops in the last bar before the boundary. With the default mode nothing changes.

**Why this priority**: E17 compares current engines with boundary-aware ones; it needs a transition engine that responds to the form position through the plan's own cue only.

**Independent Test**: `core.r6_boundary_transitions`.

**Acceptance Scenarios**:

1. **Given** a song with several sections and a pitched transition ENGINE track, **When** it is compiled in boundary-aware mode, **Then** in every section followed by another section, where placeable (scenario 6) and not skipped for a cadence (scenario 2), the last note starting in the section's last bar has an approach-tone pitch class for that boundary and ends exactly at the boundary.
2. **Given** a boundary with a declared chord at the boundary tick, **When** it is compiled in boundary-aware mode, **Then** the approach tone is the nearest pitch class of the key's scale above or below that chord's root; **Given** no declared chord there, **Then** the same rule uses the key's tonic as the arrival root; **Given** a declared cadence whose chord span ends at the boundary (negative case), **Then** the pitched pickup is skipped there and the cadence-shaped notes stay as in the default output (the fill of scenario 3 still applies).
3. **Given** a drum transition track (`tr_drum_fill`), **When** it is compiled in boundary-aware mode, **Then** in the last bar before every boundary the note velocities are non-decreasing in onset order, no velocity is lower than in the default output, and onsets and pitches equal the default output.
4. **Given** the same song and seed, **When** it is compiled twice in boundary-aware mode, **Then** the outputs are byte-identical; **Given** seeds 1, 2 and 3, **Then** each output meets scenarios 1-3.
5. **Given** any song (the 24 R6-004 songs, the planted songs and the pinned fixtures), **When** it is compiled in default mode or with no mode given, **Then** its output is byte-identical to the output before this feature.
6. **Given** the last section of a song (its end is the song end, not a boundary), a section whose last bar holds no transition note, or an approach tone that does not fit the register or would duplicate a note (negative cases), **When** compiled in boundary-aware mode, **Then** that cell is left as in the default output and the compile succeeds with no new diagnostic.
7. **Given** a song mixing transition and other engines, **When** it is compiled in boundary-aware mode, **Then** every non-lead track without a transition engine is byte-identical to its default-mode output, every lead track without a transition engine meets the MG-760 closing rule, and a transition-engine lead track receives the pickup of scenario 1, never the MG-760 closing tone.

---

### User Story 2 - The same opt-in flag selects the transition mode (Priority: P1)

A person or agent selects the mode with the existing `--engine-mode default|boundary-aware` flag on `midigenesis mgl compile` and `midigenesis_ws studio reproduce`; the flag gets no new value and the reproduce JSON keeps reporting `engine_mode`.

**Why this priority**: a mode that cannot be named in the run record cannot be replayed or compared.

**Independent Test**: `cli.r6_engine_mode_transition`.

**Acceptance Scenarios**:

1. **Given** `midigenesis mgl compile` of a planted transition song with `--engine-mode boundary-aware`, **When** it runs, **Then** it exits 0 and the transition track differs from the default-mode output.
2. **Given** `--engine-mode default` or no flag, **When** it runs, **Then** the output is byte-identical to the output without the flag.
3. **Given** `studio reproduce --mgl FILE --seed S --engine-mode boundary-aware --json` on the same plan, **When** it runs, **Then** the JSON reports `engine_mode: "boundary-aware"` and its `smf_sha256` equals the sha256 of the `mgl compile` output for the same plan, seed and mode.
4. **Given** an unknown value such as `--engine-mode transitions` (negative case), **When** either command runs, **Then** it exits with the usage code 2 and names the two allowed values (unchanged from MG-760).

---

### User Story 3 - The transition engine never reads the measures that judge it (Priority: P1)

The lead verifying E17 needs proof that the boundary-aware transition step does not consult the held-out seam metrics, the cadence checkers and classifier, the metric registry entry points or the key estimator, and that the step's own rules are not E29 guard metrics.

**Why this priority**: an engine tuned on its own judge makes E17 circular (MG-756 red team M1-M3).

**Independent Test**: `governance.r6_boundary_transition_heldout` (scan) and `core.r6_boundary_transitions` (rule set disjointness).

**Acceptance Scenarios**:

1. **Given** the transition engine sources and the engine path that runs the step, **When** the governance check scans them, **Then** none includes a held-out header, names a held-out function or holds a `"seam.` id filter, and the step's sources include no analysis or theory-checker header at all.
2. **Given** a planted copy of the transition source that calls a held-out function, includes a held-out header or filters `seam.` ids (negative cases, scratch copies in the build tree), **When** the check scans it, **Then** it fails naming the file and the reference, one planted case per pattern.
3. **Given** the held-out list, **When** the check runs, **Then** every listed function is still declared in a product header (a renamed function cannot silently drop out of the check).
4. **Given** the mode's declared rule set, **When** the core test compares it with the E29 held-out guard set, **Then** they share no id and no rule id starts with `seam.`; **Given** a planted rule set holding a `seam.` id, **Then** the comparison reports the overlap.

### Edge Cases

- A transition cell covers exactly one section (the cell end is the section end).
- `riser_build` places risers before every fourth bar line inside the cell; only the last bar before the cell end is shaped.
- A transition window longer than one bar (`window_bars` 2-4): only the last bar is shaped; the earlier window bars stay as in the default output.
- The arrival root itself is never an approach tone; a scale with no step neighbour in the register leaves the cell unchanged.
- An engine fallback (MG-636) replaces a failing engine: the step follows the engine that actually ran; a fallback outside the transition category is not shaped.
- Notes kept from a locked base composition are not engine output and are never shaped; THEME cells are never shaped.
- A one-section song has no boundary: nothing changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The mode is the MG-760 engine mode (`default` | `boundary-aware`, `default` when absent); this feature adds no flag value and keeps the mode opt-in until E17 reports.
- **FR-002**: In boundary-aware mode, for each ENGINE cell whose engine (the one that ran) is in the registry's `transition` category and whose section is followed by another section, the system MUST shape the cell's last bar before the boundary: pitched roles by FR-003, drum and percussion roles by FR-004. The last section, unknown positions and every other cell are unchanged.
- **FR-003**: Pickup: the last note starting in the last bar (ties: highest pitch) MUST move to the nearest pitch in the cell's register whose pitch class is an approach tone (the nearest pitch class of the key's scale strictly above or strictly below the arrival root, never the arrival root itself; ties: lower pitch) and MUST end at the boundary. Arrival root: the root of the declared chord sounding at the boundary tick (the next section's first chord), else the key's tonic. When a declared cadence's chord span ends at the boundary, the pickup is skipped for that cell, so the MG-673 cadence shaping is kept.
- **FR-004**: Fill: the notes starting in the last bar MUST get, in onset order (ties: pitch order), velocity = the maximum of their own velocity and the previous note's new velocity; onsets, durations and pitches unchanged.
- **FR-005**: The step MUST use only the plan's position-in-form cue (section index and count, declared cadences), the cell span, the declared chord at the boundary and the plan's declared key; it MUST draw no random numbers and add or remove no note, so the step is deterministic and every other cell and track is byte-identical to the output without it.
- **FR-006**: Default mode (and no flag) MUST leave every output byte-identical to the output before this feature.
- **FR-007**: In boundary-aware mode the MG-760 melody close MUST NOT be applied to transition-category cells (FR-003 shapes them instead); all other MG-760 behaviour is unchanged.
- **FR-008**: When a pickup or fill cannot be placed (no note in the last bar, no approach tone in the register, a duplicate of an existing note with the same start and pitch, final section, a declared cadence ending at the boundary for the pickup), the cell MUST be left unchanged; no new diagnostic code, no exit-code change.
- **FR-009**: The step and the engine path that runs it MUST NOT call or include any held-out measure: the seam metrics, the metric registry entry points, the cadence checkers and classifier, the notes_only key estimator, or a `seam.` id filter (the held-out list in the plan). A governance check (`governance.r6_boundary_transition_heldout`) MUST fail on any such reference and when a listed function no longer exists.
- **FR-010**: The mode's declared rule set (`transition.pickup_approach`, `transition.pickup_end`, `transition.fill_ramp`) MUST be disjoint from the E29 held-out guard set, and no rule id may start with `seam.` (MG-756 red team M3).
- **FR-011**: The seam metrics this mode fixes by its own rules are labelled `by_construction` for the MG-766 arm and are never cited as evidence of quality: `seam.closing_tonic` and `seam.closing_long_note` (the rule sets the pitch and end of the last note before the boundary; labelled for the whole arm, whether or not the transition track is the melody line the seam metric reads) and `seam.density_step` (the rule adds or removes no onset, so it equals the default arm). The labels are published in this feature's contract, outside the engine path (MG-756 red team M2). The same labels hold in the E17 exploratory transition secondary (owner decision 2026-12-06, MG-785), which measures this mode on the variant plans with one transition track each.
- **FR-012**: This feature MUST NOT change the frozen seam measure files or the seam contract (seam-metrics.md, seam-metrics.frozen.json, the measure's code files); a needed change is an owner-only seam deviation and stops this feature.
- **FR-013**: Offline only: zero outbound connections, 0 USD, no provider, no credentials and no personal data in tests or evidence; the step stays in the Qt-free core.

### Key Entities

- **Transition category**: the registry engines whose category is `transition` (eight at this feature's start).
- **Boundary window**: the last bar of a transition cell whose section is followed by another section.
- **Arrival root and approach tones**: the pitch class the next section arrives on, and the scale steps next to it.
- **Rule set**: the three declared rule ids of the mode.
- **By-construction labels**: the seam metric ids the mode fixes for its arm (FR-011).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted transition songs, 100% of placeable boundary windows (seeds 1-3) end with an approach tone ending at the boundary (pitched) or a non-decreasing velocity ramp (drums).
- **SC-002**: 100% of pinned fixture hashes and R6-004 song hashes are unchanged in default mode; in boundary-aware mode 100% of non-lead tracks without a transition engine equal their default-mode output and 100% of lead tracks without a transition engine meet the MG-760 closing rule (US1-7).
- **SC-003**: Two runs with the same plan, seed and mode are byte-identical in 100% of cases.
- **SC-004**: The governance check reports 0 held-out references in the real sources and catches 100% of the planted references; the rule set shares 0 ids with the E29 guard set.
- **SC-005**: `mgl compile` and `studio reproduce` give the same SMF sha256 for the same plan, seed and mode in 100% of cases.

## Assumptions

- MG-760 (engine mode, flag, melody close) and MG-885 are on main before this feature's code merges (research C2); MG-673's position-in-form cue is filled for every ENGINE cell by the compiler.
- One family only: the melody family is MG-760; this feature shapes transition-category engines only.
- The 24 R6-004 songs use no transition-category engine, so on them the mode is byte-identical to default; the E17 transition arm needs plans with transition tracks (a research/E17 design note, reported to the lead, not changed here).
- Clarification answers recorded in `## Clarifications` are reversible lead decisions.
