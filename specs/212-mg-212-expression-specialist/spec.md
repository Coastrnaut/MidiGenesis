# Feature Specification: MG-212 Expression specialist

**Feature Branch**: `worktree-agent-a5a5dbbd49e42b48b` (spec directory `212-mg-212-expression-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-212 Expression specialist: Design articulation, phrasing, velocity and timing curves. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No arbitrary jitter, deterministic bounded application. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: How exactly is "arbitrary jitter" measured? → A: Per track and section, onsets are the distinct note starts in order; an onset's velocity is the rounded mean of its notes. Metric weight w: 3 on the bar line, 2 on the half bar (meters with an even numerator of at least 4), 1 on other beats, 0 off the beat. Residual r = velocity - mean velocity of the section's onsets with the same weight (so a regular accent pattern is not jitter). A reversal at onset i is when r(i) - r(i-1) and r(i+1) - r(i) have opposite signs and both magnitudes are at least 6. Velocity jitter = reversals / (onsets - 2). Timing jitter uses the same reversal rule on signed offsets from the nearest sixteenth (PPQ/4) grid line with step max(2, PPQ/48) ticks. A finding needs at least 8 onsets and a jitter of at least 0.25; it is linked to the bar of the first reversal. Flat dynamics (info): velocity range below 4 over at least 8 onsets. Clipped (warning): any velocity 1 or 127.
- Q: What exactly does each shape do? → A: x = onset index / (onsets - 1) over the shaped onsets (0.5 for one onset); base = rounded mean velocity of the shaped notes before shaping; offset is the same for every note of an onset. phrase_arch: round(depth/2 x (2 sin(pi x) - 1)); crescendo: round(depth x (x - 0.5)); diminuendo: round(depth x (0.5 - x)); metric_accent: round(depth x (w/3 - 0.5)). Velocity shapes set velocity = clamp(base + offset, 1, 127). cadence_ritardando delays each note starting in the last shaped bar by round(maxShift x y^2), y = position in the bar (0..1), and shortens it if needed so it ends inside the shaped bars and before the next note of the same pitch (at least 1 tick); velocities unchanged. articulation_contrast: notes of at most half a beat become staccato, notes of at least two beats legato, others normal, each only when the track's instrument (MG-211 resolution) supports it.
- Q: What are the limits and defaults? → A: depth 1..40 (default 16); maxShift 1..PPQ/4 ticks (default PPQ/12). Shape "" proposes all six. No seed is used.
- Q: Which bars are shaped and how is the change applied? → A: Bars of the section where no locked note of the track and no locked chord overlaps form runs of consecutive bars; notes crossing a run's edge are kept unchanged. Each run becomes one exact note directive (PATCH) that clears the run's notes and writes every shaped note back with its pitch, position, length, velocity and articulation. The candidate is the plan with these patches appended, compiled over the current score with the score's seed (a plan revision). The dry run must pass the lock invariant, reproduce every note outside the runs exactly and the intended notes inside them; otherwise the candidate is dropped with the reason.
- Q: How are candidates ranked? → A: score = 0.5 x (1 - velocity jitter after) + 0.5 x fit, with energy change d = next section energy - this section energy (0 for the last section): crescendo 0.5 + d, diminuendo 0.5 - d, cadence_ritardando 0.75 when d <= 0 else 0.25, others 0.5; clamped to 0..1. Ties keep the shape order above.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Expression review: dynamics, timing, articulation and jitter (Priority: P1)

The producer asks the expression specialist how the parts are performed. For every pitched track and section, the
specialist profiles the following:

- velocity: mean, range and clipping at the MIDI limits;
- timing offsets from the metric grid;
- the articulation mix.

It reports these findings, each linked to bar and track:

- **velocity jitter**: velocities that zig-zag up and down from note to note by more than a small step, beyond what
  the metric accent pattern explains (arbitrary jitter);
- **timing jitter**: onsets that zig-zag early and late around the grid;
- **flat dynamics**: a phrase with almost no velocity change (informational);
- **clipping**: velocities pinned at 1 or 127.

**Why this priority**: The acceptance names "no arbitrary jitter". The review is the measuring instrument.

**Independent Test**:

- A hand-built track whose velocities alternate by 20 is reported for velocity jitter.
- A track whose onsets alternate 6 ticks early and late is reported for timing jitter.
- A smooth crescendo and a regular strong-weak accent pattern are not reported.
- A constant-velocity phrase is reported as flat.
- A velocity of 127 is reported as clipped.

**Acceptance Scenarios**:

1. **Given** a snapshot, **Then** every finding names its bar, section and track, and every track-section profile is listed.
2. **Given** a score with no pitched notes, **Then** the review says so (`orch.expr.no_tracks`).

---

### User Story 2 - Shape a phrase with a deterministic, bounded curve (Priority: P1)

The producer asks the specialist to shape one track in one section. The shape is one of these:

- a phrase arch (louder towards the middle);
- a crescendo;
- a diminuendo;
- a metric accent pattern;
- a cadence ritardando (the last bar slightly delayed);
- an articulation contrast (short notes detached, long notes connected).

The producer can name one shape, or receive all applicable shapes ranked.

The specialist keeps every pitch, every note and their order. It changes only velocity, onset and duration in the
last bar for the ritardando, and articulation. Every change stays within stated bounds:

- the velocity offset from the phrase's mean is at most half the depth;
- the timing shift is at most the maximum shift;
- velocities stay in 1..127.

The same request always gives the same result: no randomness and no seed dependence. A velocity shape replaces
jittery velocities with the smooth curve, so the result never has arbitrary jitter.

Each candidate is applied to a private copy as a plan revision with exact note directives, and the copy is checked
for these:

- the lock invariant;
- unchanged material outside the shaped bars;
- the bounds;
- no added jitter in the property the shape changes.

**Why this priority**: This is the generation side: "deterministic bounded application" of articulation, phrasing,
velocity and timing curves.

**Independent Test**:

- On a jittery phrase, every velocity shape removes the jitter finding.
- Every changed note is checked against a test-side recount of the bounds: velocity offset within depth/2 of the
  mean, timing shift within the maximum, pitch and order unchanged.
- Repeating the request, with any seed, gives identical results.
- Notes outside the section are unchanged.

**Acceptance Scenarios**:

1. **Given** a depth or shift outside its limits, an unknown shape, track or section, or a drum track, **Then** the request is refused (`orch.expr.bad_request`).
2. **Given** a section whose energy rises into the next section, **Then** the crescendo ranks above the diminuendo.

---

### User Story 3 - Locks and proposals (Priority: P2)

These rules apply:

- A locked track or section is refused with `orch.expr.locked`.
- Bars with locked notes or locked chords are left exactly as they are, and listed with the reason.
- A chosen candidate becomes an MG-202 plan-revision proposal authored by `expression_specialist`.
- Nothing changes before the user approves.
- The approved result equals the dry run.

### User Story 4 - Optional provider commentary (Priority: P3)

As for the earlier specialists: an optional, bounded and minimized commentary over the symbolic findings, with an
offline fallback and honest mock labelling.

### Edge Cases

- A section with fewer than 8 onsets of the track: no jitter or flat-dynamics finding (too short to judge).
- Chords (several notes at one onset) are treated as one onset for jitter; all their notes receive the same velocity offset.
- Notes crossing the edge of the shaped bars are left unchanged.
- If every bar of the section is locked or crossed, the result is `orch.expr.infeasible` with the reasons.
- If the plan no longer reproduces the current score outside the shaped bars (for example after a regeneration with
  another seed), the candidate is dropped with that reason. Notes are compared by start, length, pitch, velocity and
  articulation.
- A shape that changes nothing (for example, articulation contrast on notes that already have it) is dropped as empty.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST profile each pitched track per section and report velocity jitter, timing jitter, flat dynamics and clipping, each linked to bar, section and track.
- **FR-002**: Shapes MUST be deterministic functions of the existing notes, the section and the request only (no randomness, no seed).
- **FR-003**: Application MUST keep pitches, note count and order. It MUST bound the velocity offset by depth/2 around the phrase mean and the timing shift by the maximum shift, keep velocities in 1..127, and change nothing outside the shaped bars.
- **FR-004**: Velocity shapes MUST leave no velocity jitter finding. No shape may increase the jitter measure of the property it changes (velocity jitter for velocity shapes, timing jitter for the ritardando); the properties a shape does not change stay identical.
- **FR-005**: Candidates MUST be applied as plan revisions with exact note directives and dry-run on private copies with the MG-202 lock invariant. Locked tracks and sections MUST be refused, and bars with locked notes or chords MUST be kept unchanged.
- **FR-006**: Candidates MUST become MG-202 plan-revision proposals authored by `expression_specialist`.
- **FR-007**: Provider use MUST follow the MG-203 policy.

### Key Entities

- **Expression profile**: track, section, onsets, mean velocity, velocity range, clipped count, velocity jitter, timing jitter, articulation counts.
- **Expression review**: profiles, findings, summary, provenance.
- **Expression request**: track, section, shape (or all), depth, maximum timing shift.
- **Expression candidate**: shape, shaped bars, kept bars with reasons, notes after shaping, the largest velocity and timing change, jitter before and after, score, rationale, revised plan.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the tests, 100% of shaped notes stay within the stated velocity and timing bounds and keep their pitch and order, by independent recount.
- **SC-002**: 0 velocity-jitter findings remain after any velocity shape, and no shape increases the jitter measure of the property it changes.
- **SC-003**: Identical requests, and requests that differ only in seed, give byte-identical candidates.
- **SC-004**: 0 locked notes change; notes outside the shaped bars are unchanged; existing Debug, Release and core-only suites keep passing.

## Assumptions

- The shapes follow the rule-based view of performance expression. Two register sources record it:
  - S026 (KTH rule system): phrase arches, final ritardando and metric accents;
  - S027 (Todd): dynamics follow phrase structure.

  The constants are original, and no perceptual claim is made.
- The catalog expression strategies (MG-248, `ex_*`) draw their own base line, so they cannot shape existing notes.
  The specialist instead reuses their documented curve maps and metric weights for consistency, and edits existing
  notes through exact note directives.
- Tempo maps, pedalling, controller curves and audio rendering are out of scope.
