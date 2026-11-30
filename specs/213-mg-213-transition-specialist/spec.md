# Feature Specification: MG-213 Transition specialist

**Feature Branch**: `worktree-agent-a5a5dbbd49e42b48b` (spec directory `213-mg-213-transition-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-213 Transition specialist: Bridge section changes with pickups, fills, harmonic connection and silence. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No out-of-range events and boundary analysis. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: How is each boundary device detected? → A: B is the boundary tick, bar = last bar before B, beat = the beat length there. Pickup: a foreground track (lead, winds, brass; MG-211 layers) has a note starting in [B - beat, B) and a note starting in [B, B + beat). Fill: a rhythm track's last bar before B has at least 1.5 x the mean hits of the section's other bars (above 0), or a tom (41, 43, 45, 47, 48, 50). Silence: a general pause, an interval of at least one beat inside the last bar in which no note of any track sounds. Harmonic connection from the chords sounding at B - 1 and at B: `dominant` when the earlier root is a fifth above the later root (difference 7 semitones), else `common_tone` when they share a pitch class, else `none`; `unknown` when either chord is missing or unparsable.
- Q: What exactly are abrupt changes, hanging notes and out-of-range events? → A: Abrupt (warning): |energy(next) - energy(previous)| >= 0.3 and no pickup, fill or silence. Harmonic gap (info): connection `none`. Hanging note (warning): a note sounding across B (start < B < end) on a track that does not play in the next section (plan). Out of range (warning), within the boundary zone [B - bar, B + bar): a pitched note outside the track's plan REGISTER (when set) or else its MG-211 instrument range; a rhythm-track key outside the GM percussion keys 35..81; and anywhere, a note ending after the end of the score. Findings are linked to the first bar of the next section.
- Q: Which strategies serve each device and how is a candidate built? → A: pickup -> tr_motif_pickup, fill -> tr_drum_fill, harmonic -> tr_pivot_bridge, silence -> tr_dropout, thinning -> tr_rhythmic_thinning, sweep -> tr_register_sweep, ramp -> tr_energy_ramp; with no device, every registered `transition` strategy whose roles include the track's role, in catalog order rotated by the seed. One transaction: `adjust_track` engine = strategy, `regenerate_phrase` of the window bar (the last bar of the previous section; the catalog default window of one bar), `adjust_track` engine = the planned engine (restored). Attempts pair strategies round-robin with seeds ctx.seed, ctx.seed+1, ... (at most 4 x candidates).
- Q: How is the requested device confirmed after a candidate? → A: fill: the boundary fill detector holds for the track; pickup: the pickup detector holds for the track; silence: the track itself sounds nothing for at least one beat of the window (a dropout; a general pause needs all tracks); harmonic: the last window note's pitch class belongs to the arrival chord (chord at B); thinning, sweep and ramp have no detector and need only the range checks. With no device requested, each candidate is checked for its own strategy's device.
- Q: How are candidates kept distinct and ranked? → A: Jaccard distance over (tick, pitch) of the window notes at least 0.1 from the current window and every kept candidate. score = 0.5 x fit + 0.5 x (1 when a detector confirmed the device, 0.5 when the device has none), with d = energy change: fit = 0.5 + d for fill, pickup, sweep and ramp; 0.5 - d for silence and thinning; 0.5 for harmonic; clamped to 0..1.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Boundary analysis (Priority: P1)

The producer asks the transition specialist how the sections connect. For every boundary between two consecutive
sections it reports:

- the boundary bar;
- the energy change across the boundary;
- the transition devices present:
  - a **pickup**: a melodic note in the last beat leading into the next section;
  - a **fill**: a denser last bar or toms on a drum track;
  - a **silence**: a beat-long general pause before the boundary;
- the **harmonic connection**: dominant to tonic, a shared chord tone, or no connection;
- the notes sustained across the boundary.

Each finding is linked to the boundary bar and the tracks involved:

- an **abrupt** change: a large energy jump with no pickup, fill or silence;
- a **harmonic gap**: no shared tone and no dominant connection (informational);
- a **hanging note**: a note held across the boundary on a track that does not play in the next section;
- **out-of-range events**: notes near the boundary outside the track's register or playable keys, or notes running past
  the end of the piece.

**Why this priority**: This is the acceptance: "boundary analysis" and "no out-of-range events".

**Independent Test**: on hand-built scores, each of these is detected or reported at its boundary bar:

- an energy jump without devices;
- a drum fill;
- a pickup;
- a one-beat general pause;
- G to C (dominant);
- C to F# minor (harmonic gap);
- a hanging note;
- an out-of-register note.

**Acceptance Scenarios**:

1. **Given** a snapshot with n sections, **Then** n - 1 boundaries are reported, each with its bar, energy change, devices and harmonic connection.
2. **Given** a score with a single section, **Then** the review says so (`orch.tr.no_boundaries`).

---

### User Story 2 - Bridge a boundary with a device (Priority: P1)

The producer asks for transition candidates into a section. They name the boundary by the section it leads into, a
track, and optionally a device: pickup, fill, harmonic bridge, silence (dropout), thinning, register sweep or energy
ramp.

The specialist uses only the catalog transition strategies that suit the track. It regenerates only the transition
window, which is the last bar before the boundary. The track's planned engine is kept, so the rest of the part and
the plan are unchanged.

Each candidate is dry-run on a private copy and kept only when all of these hold:

- every window note lies inside the window and ends by the boundary;
- every window note is inside the track's register or playable keys, with a valid velocity;
- every other note in the composition is unchanged;
- the requested device is detected at the boundary afterwards, where a detector exists (pickup, fill, silence,
  harmonic connection).

Candidates are deterministic per seed and distinct, and they are ranked by how well the device suits the energy
change.

**Why this priority**: This is the generation side of the feature: "bridge section changes with pickups, fills,
harmonic connection and silence".

**Independent Test**: these are checked against an independent recount:

- every candidate has zero out-of-range events;
- notes outside the window are unchanged;
- the planned engine is restored;
- a fill candidate for the drums is detected as a fill;
- a pickup candidate for the lead is detected as a pickup.

**Acceptance Scenarios**:

1. **Given** the same seed, **Then** the candidates are identical.
2. **Given** the first section, an unknown section, track, device or strategy, a device unsuited to the track, or a section override engine, **Then** the request is refused (`orch.tr.bad_request`).

---

### User Story 3 - Locks and proposals (Priority: P2)

A locked track, or a locked section before the boundary, is refused (`orch.tr.locked`). Locked notes in the window
survive. A chosen candidate becomes an MG-202 transaction proposal authored by `transition_specialist`; nothing
changes before approval, and the approved window equals the dry run.

### User Story 4 - Optional provider commentary (Priority: P3)

As for the earlier specialists: an optional, bounded and minimized commentary over the symbolic findings, with an
offline fallback and honest mock labelling.

### Edge Cases

- A boundary where neither side has a chord: the harmonic connection is `unknown`.
- A track that is not active in the section before the boundary is refused (`orch.tr.bad_request`).
- If no candidate passes within the attempt bound, the result is `orch.tr.infeasible`, with every drop reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST report every boundary with its bar, energy change, devices (pickup, fill, silence), harmonic connection and crossing notes, plus abrupt, harmonic-gap, hanging-note and out-of-range findings linked to the boundary bar and tracks.
- **FR-002**: Candidates MUST use only registered transition strategies suiting the track and regenerate only the transition window, restoring the track's planned engine in the same transaction.
- **FR-003**: Every returned candidate MUST have zero out-of-range events in the window, leave every other note unchanged, and show the requested device where a detector exists.
- **FR-004**: Candidates MUST be deterministic per seed and distinct, with at most 8 returned and at most 4 x candidates attempts.
- **FR-005**: Locked tracks and sections MUST be refused, and locked notes MUST survive (MG-202 lock invariant on every dry run).
- **FR-006**: Candidates MUST become MG-202 transaction proposals authored by `transition_specialist`.
- **FR-007**: Provider use MUST follow the MG-203 policy.

### Key Entities

- **Boundary**: from section, to section, bar, tick, energy change, devices, harmonic connection, chords, crossing notes.
- **Transition review**: boundaries, findings, summary, provenance.
- **Transition request / candidate**: into section, track, device, candidates, strategies. Each candidate has an id, strategy, device, seed, window notes, out-of-range count, the devices detected after, metrics, score, rationale and transaction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of returned candidates in the tests have 0 out-of-range events in an independent recount, and 0 changed notes outside the window.
- **SC-002**: Every hand-built device and problem is reported at its boundary bar, and each boundary of a multi-section fixture is analysed.
- **SC-003**: Fill and pickup candidates are detected as the requested device after the change.
- **SC-004**: 0 locked notes change; existing Debug, Release and core-only suites keep passing.

## Assumptions

- Transition devices follow general formal-function practice: S017 (Caplin, formal functions) and S060 (McAdams et
  al., grouping across boundaries, the source the catalog transition strategies cite). Thresholds are original
  defaults.
- The window is the catalog default: one bar. Longer windows need a plan parameter and are out of scope for a
  transaction.
- Tempo changes, key changes and cross-section form planning are non-goals. Those belong to the lead composer and the
  harmony specialist.
