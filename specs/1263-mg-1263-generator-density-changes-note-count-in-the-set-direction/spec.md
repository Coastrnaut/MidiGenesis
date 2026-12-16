# Feature Specification: Generator density changes note count in the set direction

**Feature Branch**: `feat/mg-1246-1283-portability-export` (group G-G)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1263 (source group PG-39; key R-IDEA-22415). Generator density 0.4 and 0.6 on the same song and seed give
outputs that differ in note count in the direction of the setting. AC-1: note count at 0.6 exceeds note count at 0.4
for each density-taking strategy [pass: dev song, fixed seed / fail: byte-identical outputs (X3 truncation)]. Nearest:
MG-653 (pass; warns instead of truncating).

## Clarifications

### Session 2026-12-12

Autonomous run (lead standing rule): each question resolved with the recommended default.

- Q: Should the existing whole-number `density` change meaning instead of adding a parameter? → A: No. Historical plans and fixtures use fractional `density` (played rounded down) and their hashes are pinned; MG-621/MG-653 tests require the rounding warning. A new opt-in `density_level` (0..1; off when left out, which is stored as -1) carries the level; rejected alternative recorded here.
- Q: How is a fractional notes-per-beat value realised? → A: n = 1 + 3 x level; per phrase, beat j (counted from the phrase start) gets floor(n) + 1 grid steps when floor((j + 1) x f) > floor(j x f) with f = n - floor(n), else floor(n) steps (an even Bresenham spread); a whole n uses the existing grid unchanged.
- Q: What is the "dev song" of the acceptance test? → A: `midigenesis preview <strategy> --param density_level=L --seed 1 --bars 8` (the X3 preview context), note count read from the command's own `notes=` report; plus one MGL plan compiled at 0.4 and 0.6 for `contour_arch`.
- Q: Does the discovery lab or song planner set `density_level`? → A: No; opt-in, never sampled, never set by section energy (only the existing `density` mapping), so planner outputs are unchanged.

## Background

The paper's X3 experiment set a normalised density level L in {0.2, 0.4, 0.6, 0.8} for the six contour strategies
(`contour_ascending`, `contour_descending`, `contour_arch`, `contour_inverted_arch`, `contour_wave`, `contour_flat`),
mapped onto the `density` range 1..4 as 1 + 3L. `density` is a whole number of notes per beat and a fraction is
rounded down (MG-621 mismatch item 15; MG-653 made the rounding visible as a warning), so 0.4 (2.2) and 0.6 (2.8) both
played as 2 and gave byte-identical songs. Historical plans and fixtures use fractional `density` values (for example
2.5, played as 2), and their outputs are pinned, so the meaning of `density` itself cannot change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A density level moves the note count (Priority: P1)

A person or an AI role sets a density level for a density-taking strategy (a fraction from 0 to 1, as X3 did) and gets
more notes at a higher level and fewer at a lower one, with no dead zone between whole-number steps.

**Why this priority**: A control whose nearby values give identical output misleads people and models alike (X3).

**Independent Test**: For each of the six density-taking strategies, preview the same section with the same seed at
level 0.4 and at level 0.6; the 0.6 output has more notes.

**Acceptance Scenarios**:

1. **Given** a density-taking strategy, a fixed dev song context and seed 1, **When** it is generated at
   `density_level` 0.4 and at 0.6, **Then** the note count at 0.6 is greater than at 0.4, for each of the six strategies.
2. **Given** the same strategy and seed, **When** it is generated at levels 0.2, 0.4, 0.6 and 0.8, **Then** the note
   counts do not decrease from one level to the next (pinned in the test for seed 1).
3. **Given** an MGL plan with `PARAM density_level = 0.6` on a contour track, **When** it is compiled, **Then** the plan
   validates without warnings for that parameter and the track has more notes than the same plan at 0.4.

---

### User Story 2 - Existing songs do not change (Priority: P1)

Every plan, preset, fixture and census that does not set the new level plays exactly as before.

**Why this priority**: Determinism pins and research records depend on unchanged outputs.

**Independent Test**: The X1 census, the golden tests and the MG-653 parameter-integrity tests pass unchanged.

**Acceptance Scenarios**:

1. **Given** no `density_level` (default), **When** any strategy runs, **Then** its output is byte-identical to before.
2. **Given** `PARAM density = 2.5`, **When** validated, **Then** `mgl.sem.param_truncated` is still reported as before.

### Edge Cases

- `density_level` left out (stored as its default, -1; any value below 0) means "off": `density` decides, as before. An
  explicit 0 is the lowest level, one step per beat (review 2026-12-12: 0 meant "off" and played denser than 0.01).
- `density_level` above 1 or below -1 is refused by the existing parameter range check (`mgl.sem.param_range`, CLI range
  refusal).
- When both are set, `density_level` (0 or above) decides the note grid and `density` is ignored for that call.
- A level of 1 gives 4 notes per beat, the top of the `density` range.
- The discovery lab never samples the new switch (opt-in, as MG-621's switches), so its cycles still reproduce.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each density-taking strategy MUST accept an opt-in parameter `density_level` in 0..1; the default
  -1 (and any value below 0) is off. A caller that writes every default explicitly MUST get the default sound.
- **FR-002**: At 0 or above, the strategy MUST play 1 + 3 x `density_level` notes per beat on average over each phrase, using a
  fractional grid (whole beats split into the lower or the next whole number of steps, spread evenly), so any two
  levels whose notes-per-beat values differ by at least one step per phrase give different grids.
- **FR-003**: For seed 1 on the dev song context, the note count at level 0.6 MUST exceed the note count at level 0.4
  for every density-taking strategy, and the counts at 0.2, 0.4, 0.6 and 0.8 MUST be non-decreasing. Level 0
  MUST NOT give more notes than any higher level (checked without rests at 0, 0.01 and 0.2).
- **FR-004**: With `density_level` at its default, every output MUST be byte-identical to before (the existing
  `density` rounding and its warning stay).
- **FR-005**: The parameter MUST be listed with a plain description in the strategy catalogue and accepted wherever
  strategy parameters are accepted (CLI preview `--param`, MGL `PARAM`, role parameters), with the existing range
  checks.

### Key Entities

- **density_level**: opt-in strategy parameter, 0..1, default -1 (off).
- **Density-taking strategy**: a strategy that declares the `density` parameter (today the six contour strategies).

## Success Criteria *(mandatory)*

- **SC-001**: 6 of 6 density-taking strategies give more notes at level 0.6 than at 0.4 (seed 1, dev context).
- **SC-002**: 0 changed hashes in the X1 census, golden tests and parameter-integrity tests.
- **SC-003**: Level response is monotone over 0.2/0.4/0.6/0.8 for 6 of 6 strategies at seed 1.

## Assumptions

- "Density 0.4 and 0.6" in the acceptance are the X3 normalised levels; the new opt-in parameter is the product
  surface for them (the whole-number `density` keeps its pinned meaning).
- The dev song context is the preview context (C major, 4/4, 8 bars), the same one X3 used.
- Rest probability and the existing random note-lengthening still apply, so the strict comparison is pinned for seed 1
  rather than claimed for every seed.
