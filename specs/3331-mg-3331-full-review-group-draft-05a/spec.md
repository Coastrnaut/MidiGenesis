# Feature Specification: MG-3331 Control response at a fixed seed

**Feature Branch**: `feat/spec-ahead-9`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-05a (owner decision 297, group R7-G097). Its twelve acceptance criteria share one wording:
"changed notes per bar, velocity and density, or reason nothing changed". Anchors: MG-653 (parameter integrity), MG-894 (section
energy ramps velocities), MG-919 (lab control).

## Background: what exists on main

- `studio plan set` (the E03 edit) sets one control of a plan as text: density, energy, tension, velocity or swing, on every
  SECTION line or on one named section.
- `studio plan diff` shows how a song would change if a plan were applied at a seed, by track and by section. It writes
  nothing.
- The plan checker refuses out-of-range engine values (`mgl.sem.param_range`). It warns when a value is rounded down for an
  engine that acts on whole numbers only (`mgl.sem.param_truncated`, MG-653).
- Nothing compares two settings of one control at one seed and says, per track and per bar, what changed (note count,
  velocity, density) or why nothing did.

This feature adds that report and reuses the existing pieces.

## Which source ask each criterion stands for

The ledger gives all twelve criteria the same wording. Each one stands for its own ask:

| AC | Source ask | What that ask adds | Covered by |
|----|-----------|--------------------|------------|
| AC-1 | CX002-0003 | Compare a control at several settings on one seed, and tell inactive controls from small changes. | US2 scenario 1 (inactive is not a small change) |
| AC-2 | CX007-0232 | Notes per bar. Label failed comparisons as unavailable. Two identical levels are not a plateau. | US1 scenario 1, US3 scenarios 1 and 2 |
| AC-3 | CX007-0238 | Note count apart from attack velocity. "No notes" apart from soft notes and from a knob with no effect. | US1 scenario 2, Edge Cases (empty bars) |
| AC-4 | CX012-0008 | Density, velocity and articulation reported separately, and knob movement apart from changed notes. | FR-003, US1 scenario 2 |
| AC-5 | CX012-0064 | Show what cannot be reached, and the value that was reached. | US3 scenario 1 (out of range is refused with its range) |
| AC-6 | CX014-0179 | Show the value that took effect and the step that clamped or rounded it. | US2 scenario 3 (rounded value with the step named) |
| AC-7 | CX014-0208 | Show which instrument responds. | FR-002 (per track, with its engine and role) |
| AC-8 | CX015-0023 | Vary exactly one control at one seed. | FR-001, FR-006 (only that control's lines differ) |
| AC-9 | CX015-0169 | The musical consequence, not an event or byte diff. | FR-003 (counts of notes, not hashes); SC-002 |
| AC-10 | CX016-0056 | A one-section change must change that region or give its no-effect reason. A changed file hash alone is not enough. | US1 scenario 3 (--section, changes inside and outside the section) |
| AC-11 | CX016-0105 | An engine value written in an IN block takes precedence. Check it at 0 and 1, and inspect the notes per role. | US2 scenario 2 (overridden, naming the IN block) |
| AC-12 | CX017-0039 | Declare the changed control and keep the arrangement context. | FR-006 (the reply names the one control and confirms the sections and tracks are the same) |

The draft's own rows map as follows:
- energy 0.1 against 0.4, the per-bar difference: US1 scenario 1;
- an inactive control with its engine named: US2 scenario 1;
- overridden, naming the override: US2 scenario 2;
- note count apart from velocity: US1 scenario 2;
- the clamp shown: US2 scenario 3 and US3 scenario 1.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run).

- Q: Which seed is used when none is given? → A: the same default that `studio plan diff` uses, and the reply states it.
- Q: Which status wins when several reasons apply to one track? → A: the order is `inactive`, then `overridden`, then `rounded`,
  then `changed` or `unchanged_at_seed`. A track gets exactly one status.
- Q: How are velocity and density measured for a bar? → A: velocity is the mean velocity of the track's notes that start in
  that bar, and null when there are none. Density is the number of notes that start in the bar divided by its beats in the
  bar's metre.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what one control changed, bar by bar (Priority: P1)

A musician sets a control to two values at the same seed. For each track and each bar, they see how many notes were added or
removed, how the velocity moved and how the density changed.

**Why this priority**: this is the response the asks want.

**Independent Test**: run the report on the shipped fixture plan with energy 0.1 and 0.4 at seed 7.

**Acceptance Scenarios**:

1. **Given** the fixture plan, **When** the musician compares energy 0.1 with 0.4 at seed 7, **Then** each track that changed
   lists, per bar, the notes added, the notes removed, the mean velocity before and after, and the notes per beat before and
   after. The track's status is `changed`.
2. **Given** a track whose engine raises velocity with energy but adds no notes (a section-energy velocity ramp, MG-894),
   **When** energy is compared, **Then** that track shows 0 notes added and 0 removed, and a positive velocity change. The two
   are never folded into one "changed" number.
3. **Given** `--section chorus`, **When** energy is compared, **Then** only the chorus SECTION line is edited. The report gives
   the changes inside the chorus bars and outside them separately. A change outside the section is listed, never hidden.

---

### User Story 2 - Learn why nothing changed (Priority: P1)

When a track does not change, the musician sees the reason. Each reason is a different status.

**Why this priority**: an inactive control must not look like a small musical change, or like a control that the plan
overrides.

**Independent Test**: fixture tracks built for each reason.

**Acceptance Scenarios**:

1. **Given** a track whose engine has no parameter of that name (swing on an engine without swing), **When** swing is
   compared, **Then** the track's status is `inactive`, with the engine's id. Its changes are not reported as a small change.
2. **Given** a track whose IN block sets the same engine parameter explicitly (for example `PARAM energy 0.5`), **When** the
   section energy is compared at 0 and at 1, **Then** the status is `overridden`. It names the override (section, track,
   parameter and value) and is distinct from `inactive`. The notes are listed per role, so the overridden track is visibly
   unchanged while other tracks move.
3. **Given** any compared track, **When** the report is shown, **Then** it gives, for both values, the requested value and the
   effective value that the track's cells hold in the edited sections (section energy start and end, density, or the explicit
   parameter). Where they differ, it names the step (`override`, `ramp` or `truncated`). The status is `rounded` only when an
   engine whose parameter of that name is whole-number or truncated makes both values effectively equal. None of today's
   engines takes the five plan-set controls as whole numbers, so this case is checked with a planted engine description.
4. **Given** a track whose engine reads the control, but whose notes are identical at this seed, **When** compared, **Then**
   the status is `unchanged_at_seed`. It differs from `inactive`, because the engine did read the value.

---

### User Story 3 - Values that cannot be compared (Priority: P2)

A value the plan cannot hold, or a plan that does not compile, gives an explicit state, not an empty report.

**Why this priority**: a missing comparison must never look like "no change".

**Independent Test**: out-of-range values and a plan that does not compile.

**Acceptance Scenarios**:

1. **Given** density 1.4, **When** the musician asks for the comparison, **Then** nothing is compiled. The reply names the
   requested value and the allowed range (0 to 1), and exits with a usage error. The product never clamps a plan value without
   saying so.
2. **Given** a plan that fails to compile at one of the two values, **When** compared, **Then** the comparison's status is
   `unavailable`, with the diagnostic and the value that failed. Two identical values are refused as a usage error, because
   they compare nothing.

### Edge Cases

- A bar that is empty at both values is reported as `no_notes`, distinct from soft notes and from no change.
- A track that exists at only one of the two values (the swing probe track): listed as added or removed.
- A song with no head yet (`--input` only): the plan is compiled on its own, as `studio plan diff` does.
- Stored projects replay unchanged: the command writes nothing and does not change the head.
- Locked tracks or regions are only read here. No song kind changes, so the MG-3928 lock note does not apply.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio plan response --mgl PLAN --param P --from A --to B [--section S] [--seed N]` MUST compile the plan twice
  at the same seed: once with the control at A and once at B. It changes the plan exactly as `studio plan set` does. P is one of
  density, energy, tension, velocity or swing.
- **FR-002**: For each track, the reply MUST give its name, its role, its engine and exactly one status (in the order of
  precedence of the Clarifications). The status is one of:
  - `changed`;
  - `inactive`: the engine has no such parameter and the track's notes are identical. A change without such a parameter
    (for example through the section velocity ramp) is `changed`;
  - `overridden`: the track or its IN block sets the same parameter explicitly, and the notes are identical. The override is
    named;
  - `rounded` (both values have the same effective value after a whole-number or truncated engine parameter);
  - `unchanged_at_seed`;
  - `added` or `removed` (the track exists at only one value).
- **FR-003**: For each changed track and each bar, the reply MUST give notes added, notes removed, mean velocity at A and at B,
  notes per beat at A and at B, articulation changes, and the notes at velocity 1 or 127 (`at_limit`). Each is a separate field. Byte or hash equality alone is never a
  status.
- **FR-004**: With `--section`, each track's counts MUST be split into the bars inside the section and the bars outside it.
- **FR-005**: A value outside the control's range MUST be refused before any compile. The reply names the requested value and
  the range. A compile failure at either value MUST give the report (not a track) the status `unavailable`, with the diagnostic and
  the failing value. It exits 0, because it is a result, not a usage error.
- **FR-006**: The reply MUST name the one control and its two values. It MUST confirm that the two plans differ only in that
  control's lines, and that both compiled songs have the same sections and the same tracks (apart from the swing probe track).
- **FR-007**: Nothing is written. There is no provider call and no spend, and the core part stays Qt-free.

### Key Entities

- **Response report**: schema `mg.plan.response/1`, param, from, to, seed, section, the plan lines changed, arrangement_same,
  and tracks.
- **Track response**: name, role, engine, status, override, requested and effective (for both values), step, and bars.
- **Bar response**: bar, in_section, added, removed, velocity_a, velocity_b, density_a, density_b, articulation_changed, at_limit and
  no_notes.

## Success Criteria *(mandatory)*

- **SC-001**: 12 of 12 source-ask fixtures give the expected statuses and per-bar fields (one per AC in the table above).
- **SC-002**: On the fixture plan, every status of FR-002 except `added` and `removed` occurs at least once. Those two occur
  only with the swing probe track, and a planted compile covers them. No two statuses are given to the same track.
- **SC-003**: Running the report twice gives the same bytes. The project head and the files on disk are unchanged afterwards.

## Assumptions

- Estimate: about 4 h. Proposed splits:
  - MG-3331 (core, CLI, per-bar counts, `changed`, `inactive`, `unchanged_at_seed`, `added`/`removed`);
  - MG-3331b (`overridden` and `rounded` attribution, which need the plan checker's parameter resolution);
  - MG-3331c (the studio window response view, a GUI split for the studio window slot).
- AC-11's own example is VARIATION. `studio plan set` does not edit VARIATION, so the override rule is tested with energy, and
  VARIATION is left for when plan set supports it. This is the smallest testable reading.
- No metric registry row: notes per beat and mean velocity are counts shown in the report, not registered metrics.
- Velocity values are those the compiled song holds. Notes at velocity 1 or 127 are counted per bar (`at_limit`), because a
  change there may have been cut off by the 1-127 range.
