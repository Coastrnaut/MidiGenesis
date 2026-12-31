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
- Q: How are velocity and density measured for a bar? → A: velocity is the mean velocity of the track's notes that start in
  that bar, and null when there are none. Density is the number of notes that start in the bar per quarter note.

### Session 2026-12-25 (research's sentences, taken over 2026-12-31; they replace what this spec said before)

1. "Plan DENSITY (0 to 1, share of notes kept) is never matched with the engine parameter `density` (1 to 4 notes per beat)."
2. "Each track has a result (`changed` or `same`) and, apart from it, its causes. A cause is never given instead of a change;
   `overridden` may stand beside `changed`."
3. "If setting the control changes no line of the plan at A or at B, or the named section doesn't exist, the command is refused
   with a usage error that says so. It never reports `same`."
4. "Each bar gives added, removed, length_changed and velocity_changed as separate counts of notes, and the mean velocity change
   of the paired notes only (null when there are none)."
5. "Density is the number of notes starting in the bar per quarter note, and the field name says so."

Read for the program:

- A note is paired with the other song's note of the same start and pitch. A pair counts as length_changed when its two lengths differ,
  as velocity_changed when its velocities differ, and as articulation_changed when the articulation written on the note (normal, staccato,
  legato, accent, tenuto or marcato) differs; one pair can count in all three. A note at another start or pitch is one removed and one added.
- "Changes no line": the two plans have the same text. A value that the plan already holds at A is no reason to refuse.
- `studio plan set` sets swing only on the test part of its `--probe`, and velocity only on drum parts. So swing without
  `--probe`, and velocity on a plan without a drum part, are refused by sentence 3; `--probe` is offered here too.
- `--section` with density, velocity or swing is refused: `studio plan set` does not read the section for them, and the report
  would name a section that was not used.
- Beside `changed` only `overridden` is given. The other causes say why nothing changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what one control changed, bar by bar (Priority: P1)

A musician sets a control to two values at the same seed. For each track and each bar, they see how many notes were added or
removed, how the velocity moved and how the density changed.

**Why this priority**: this is the response the asks want.

**Independent Test**: run the report on the shipped fixture plan with energy 0.1 and 0.4 at seed 7.

**Acceptance Scenarios**:

1. **Given** the fixture plan, **When** the musician compares energy 0.1 with 0.4 at seed 7, **Then** each track that changed
   lists, per bar, the notes added, removed, with another length and with another velocity, the mean velocity change of the
   paired notes, the mean velocity before and after, and the notes per quarter note before and after. The track's result is
   `changed`.
2. **Given** a track whose engine raises velocity with energy but adds no notes (a section-energy velocity ramp, MG-894),
   **When** energy is compared, **Then** that track shows 0 notes added and 0 removed, and a positive velocity change. The two
   are never folded into one "changed" number.
3. **Given** `--section chorus`, **When** energy is compared, **Then** only the chorus SECTION line is edited. The report gives
   the changes inside the chorus bars and outside them separately. A change outside the section is listed, never hidden.

---

### User Story 2 - Learn why nothing changed (Priority: P1)

When a track does not change, the musician sees the cause. Each cause has its own name and stands apart from the result.

**Why this priority**: an inactive control must not look like a small musical change, or like a control that the plan
overrides.

**Independent Test**: fixture tracks built for each reason.

**Acceptance Scenarios**:

1. **Given** a track whose engine has no parameter of that name (swing on an engine without swing), **When** swing is
   compared (with `--probe`, so that the plan holds a swing), **Then** the track's result is `same` and its cause `inactive`, with
   the engine's id. No change of 0 is listed for it.
2. **Given** a track whose IN block for the chorus writes `PARAM energy = 0.5`, **When** the section energy is compared at 0 and at 1,
   **Then** its cause is `overridden`, with the section (chorus), the value (0.5) and the source (`in_block`; `track` when the track
   itself writes it). Its result is `changed`: section energy also scales the velocity of every engine's notes (MG-894). In the chorus
   its notes change in velocity only, with none added or removed.
   **Given** a track that writes its own DENSITY for every section it plays in, **When** the plan's DENSITY is compared, **Then** its
   result is `same` and its cause `overridden`.
3. **Given** any compared track, **When** the report is shown, **Then** it gives, for both values, the requested value and the
   effective value, that is, the value that holds for the track in each edited section. Where the two differ, it names the step:
   `override` (the track or its IN block writes its own value), `clamped` (the engine limits the value to its range) or `truncated`
   (the engine cuts it to a whole number). The cause is `rounded` only when such a limit or cut makes both requested values the same
   effective value. None of today's engines takes one of the five controls as a whole number, so this case is checked with a planted
   engine description.
4. **Given** a track whose engine reads the control, but whose notes are identical at this seed, **When** compared, **Then**
   the result is `same` and the cause `unchanged_at_seed`. It differs from `inactive`, because the engine did read the value.
5. **Given** a plan in which the control changes no line, or a section that the plan does not have, **When** compared, **Then**
   the command is refused with a usage error that says so, and reports no track.
6. **Given** a track that writes the engine parameter `density` (1 to 4 notes per beat), **When** the plan's DENSITY (0 to 1) is
   compared, **Then** the parameter is no override, and the effective values are the two DENSITY values.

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
- A track that exists in only one of the two songs: `changed`, with `present` `only_a` or `only_b`. The test part of `--probe` is in
  both songs.
- A song with no head yet (`--input` only): the plan is compiled on its own, as `studio plan diff` does.
- Stored projects replay unchanged: the command writes nothing and does not change the head.
- Locked tracks or regions are only read here. No song kind changes, so the MG-3928 lock note does not apply.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio plan response --mgl PLAN --param P --from A --to B [--section S] [--probe] [--seed N] [--input SONG | --project P
  --branch B] [--json]` MUST compile the plan twice
  at the same seed: once with the control at A and once at B. It changes the plan exactly as `studio plan set` does. P is one of
  density, energy, tension, velocity or swing.
- **FR-002**: For each track, the reply MUST give its name, its role, its engine, a result (`changed` or `same`) and, apart from
  it, its causes, each with its sections. A cause MUST NOT stand in place of a change. The causes are:
  - `overridden`: the track or its IN block writes the control itself, and that value stays while the control moves. The value
    and the source (`track` or `in_block`) are named. It MAY stand beside `changed`;
  - `inactive`: the engine has no such parameter. Given only when the result is `same`, like the three below;
  - `not_set`: the control is not written on this track (for example DENSITY on a track of written notes);
  - `rounded`: both values become one value for this engine;
  - `unchanged_at_seed`: the engine read the value and the notes are the same.

  `present` says whether the track is in both songs, `only_a` or `only_b`; a track in one song is `changed`. The plan's DENSITY
  MUST NOT be matched with the engine parameter `density`.
- **FR-003**: For each changed track and each bar, the reply MUST give, as separate fields: the counts of notes added, removed,
  length_changed, velocity_changed and articulation_changed; the mean velocity change of the paired notes only (null without a
  pair); the mean velocity at A and at B; `notes_per_quarter_a` and `notes_per_quarter_b` (notes starting in the bar per quarter
  note); and the notes at velocity 1 or 127 at A and at B. A track whose controllers differ is `changed` and says so. Byte or hash
  equality alone is never a result.
- **FR-004**: With `--section`, each track's counts MUST be split into the bars inside the section and the bars outside it.
- **FR-005**: A value outside the control's range MUST be refused before any compile. The reply names the requested value and
  the range. A compile failure at either value MUST give the report (not a track) the status `unavailable`, with the diagnostic and
  the failing value. It exits 0, because it is a result, not a usage error. A control that changes no line of the plan, an unknown
  section, and a section given with density, velocity or swing MUST be refused before any compile, and never reported as `same`.
- **FR-006**: The reply MUST name the one control and its two values. It MUST confirm that the two plans differ only in that
  control's lines, and that both compiled songs have the same sections and the same tracks: the same number of sections in the same
  order, each with the same name, first bar and length, and every track name in both songs. There is no exception for the test part of
  `--probe`: it is added to both plans, so it is in both songs.
- **FR-007**: Nothing is written. There is no provider call and no spend, and the core part stays Qt-free.

### Key Entities

- **Response report**: schema `mg.plan.response/1`, param, from, to, seed, section, the plan lines changed, arrangement_same,
  and tracks.
- **Track response**: name, role, engine, result, present, causes, effective values with their step per section, inside and
  outside totals, and bars.
- **Bar response**: bar, in_section, added, removed, length_changed, velocity_changed, articulation_changed,
  paired_velocity_change, velocity_a, velocity_b, notes_per_quarter_a, notes_per_quarter_b, at_limit_a, at_limit_b and no_notes.

## Success Criteria *(mandatory)*

- **SC-001**: 12 of 12 source-ask fixtures give the expected results, causes and per-bar fields (one per AC in the table above).
- **SC-002**: Both results and every cause of FR-002 occur at least once in the test cases, on the fixture plan or with a planted
  compile. `overridden` occurs beside `changed` and beside `same`; no other cause occurs beside `changed`.
- **SC-003**: Running the report twice gives the same bytes. The project head and the files on disk are unchanged afterwards.

## Assumptions

- Estimate: about 4 h. Proposed splits:
  - MG-3331 (core, CLI, per-bar counts, results and all causes; MG-3331b was not needed);
  - MG-3331c (the studio window response view, a GUI split for the studio window slot).
- AC-11's own example is VARIATION. `studio plan set` does not edit VARIATION, so the override rule is tested with energy, and
  VARIATION is left for when plan set supports it. This is the smallest testable reading.
- No metric registry row: notes per quarter note and mean velocity are counts shown in the report, not registered metrics.
- Velocity values are those the compiled song holds. Notes at velocity 1 or 127 are counted per bar, because a
  change there may have been cut off by the 1-127 range.
