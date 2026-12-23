# Feature Specification: MG-2413 Extends MG-267 Development metrics

**Feature Branch**: `feat/r7-g059-evaluation` (spec directory `2413-mg-2413-extends-mg-267-development-metrics`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2413 (extends the passed MG-267 development metrics). Three read-only extensions over the five MG-267 development metrics, with no new metric registry row and no change to any existing metric value (stored scores replay unchanged). AC-1 (candidate chooser, test backlog.r8_140.ac01): for a set of takes of one song made with different seeds, show each development metric per take, its change from the first take and its range, and name the metrics that are seed sensitive. AC-2 (variation report, test backlog.r8_140.ac02): report melodic novelty (the existing interval-window novelty) and rhythmic novelty (the same window rule on inter-onset intervals) as two separate values, never pooled. AC-3 (refine change report, test backlog.r8_140.ac03): when a refine changes a song, check that the refined song still stays above a deterministic shuffled copy of itself (the MG-267 shuffled control: same onsets, pitch order permuted) on development, as the original did, and flag the refine when it lost that. Each AC has a planted-fault test: the MG-267 behaviour reverted to its passed state fails the ask. Qt-free, offline, deterministic, part of mg_core analysis."

**Dependency**: MG-267 (pass). Its five metrics (development.motif_edit_distance, development.transformation_diversity,
development.thematic_return_timing, development.novelty_ratio, development.repetition_balance), their cells, classes and
values are used as they are. This feature reads them; it never changes them.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults (lead brief), not owner approvals. No blocker found (offline, Qt-free, no
registry row, no metric definition change).

- Q: How is the shuffled copy permuted so it is the same on every machine? → A: A Fisher-Yates shuffle of the melody line's pitches driven by SplitMix64 with the fixed seed 267 (integer arithmetic only, index = draw mod (i + 1)); if the result is the identity, the pitches are rotated left by one. Each note keeps its onset, duration, velocity and track; only the pitch of each melody-line note is replaced.
- Q: When are two rhythmic windows equal? → A: When the four inter-onset intervals are equal in ticks exactly (no tolerance, no tempo scaling), mirroring the exact interval match of MG-267.
- Q: Where do the reports appear in this id? → A: As an analysis API with one readable text line per report for the candidate chooser, the variation report and the refine change report; studio window and refine CLI wiring is a proposed follow-up id (keeps CLI outputs, schemas and goldens unchanged here).
- Q: Which values do the seed-sensitivity rows use? → A: The raw values (spec units) of the five registered metrics; the normalised value is not repeated. Changes and ranges are in the same raw units.
- Q: What exactly is the MG-267 "reverted" state for each planted test? → A: AC-1: a report built from the first take only (no per-take changes, no range, no seed-sensitive names); AC-2: a report holding only the MG-267 novelty ratio (rhythmic novelty absent); AC-3: a refine report without the shuffle check (no outcome, no flag). The oracle of each ask must reject that state.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Seed sensitivity of the takes in the candidate chooser (Priority: P1)

A musician compares several takes of one song, each made with a different seed, before choosing one. For every
development metric they see the value of each take, how far each take moved from the first take, the range over the
takes, and which metrics change with the seed at all, so they know which development differences are seed noise and
which hold across takes.

**Why this priority**: Choosing between takes is where the development metrics are read most often; without a seed view
a one-take difference looks like a property of the song.

**Independent Test**: Three takes (the MG-267 developed fixture, its shuffled control, and the developed fixture again)
report, for transformation diversity, the values 7, 0 and 7 classes, the changes 0, -7 and 0 from the first take, a range
of 7, and the metric named seed sensitive; a set of identical takes names no metric seed sensitive.

**Acceptance Scenarios**:

1. **Given** takes with different development, **When** the seed sensitivity is built, **Then** every one of the five metrics lists one value per take in take order, its change from the first take, its range over known values, and the seed-sensitive flag.
2. **Given** identical takes, **Then** every change is 0, every range is 0 and no metric is seed sensitive.
3. **Given** a take where a metric is unknown and another where it is known, **Then** the unknown value stays unknown (never zero), its change is unknown, and the metric is named seed sensitive because knowability changed with the seed.
4. **Given** fewer than two takes, more than 64 takes, or two takes with the same label, **Then** the report is refused with a named error.

---

### User Story 2 - Melodic and rhythmic novelty apart in the variation report (Priority: P1)

A reviewer reading a variation report wants to know whether the new material is new in its intervals, new in its
rhythm, or both. The report gives melodic novelty and rhythmic novelty as two separate values; neither is folded into
the other.

**Why this priority**: The MG-267 novelty ratio reads intervals only, so a melody that keeps its pitches and changes its
rhythm looks unchanged.

**Independent Test**: A melody that repeats one interval cell while its rhythm changes in every cell reports melodic
novelty 0.25 and rhythmic novelty above it; the MG-267 developed fixture reports melodic novelty equal to its registered
development.novelty_ratio raw value (23/32) exactly.

**Acceptance Scenarios**:

1. **Given** any melody, **Then** melodic novelty equals the registered development.novelty_ratio raw value bit for bit (same unknown state).
2. **Given** a melody with repeated intervals and changing rhythm, **Then** rhythmic novelty is greater than melodic novelty and both are shown.
3. **Given** a melody with fewer than two four-interval windows, **Then** both novelties are unknown.

---

### User Story 3 - A refine that destroys development is flagged in the refine change report (Priority: P2)

After a refine changes a song, the musician wants to know whether the refined song is still more developed than a
shuffled copy of itself, as the original was. If the original was above its shuffled copy and the refined song is not,
the refine change report says the refine lost development.

**Why this priority**: The shuffled control is the MG-267 acceptance control; keeping a song above it is the least a
refine must keep.

**Independent Test**: Original = the developed fixture; refined = the shuffled control. The report shows the original
above its shuffled copy, the refined song not above its own, and the flag "refine lost development". Refining the
developed fixture into itself keeps the status and raises no flag.

**Acceptance Scenarios**:

1. **Given** an original above its shuffled copy and a refined song not above its shuffled copy, **Then** the outcome is `lost` and the report flags the refine.
2. **Given** both above, **Then** the outcome is `kept` and nothing is flagged.
3. **Given** an original that was not above its shuffled copy, **Then** the outcome is `not_applicable` (there was nothing to keep) and nothing is flagged.
4. **Given** a song whose diversity or edit distance is unknown, **Then** the outcome is `unknown`, with the reason, and nothing is flagged.
5. **Given** the same input twice, **Then** the shuffled copies and the report are identical (deterministic).

### Edge Cases

- The melody line, cells and classes follow MG-267 exactly (Lead track, else the pitched track with the highest mean pitch; top note per onset; cells of four intervals).
- The shuffled copy permutes the pitches of the melody line's notes only (onsets, durations, velocities and every other note keep their values) with a fixed seed; if the permutation is the identity it is rotated by one position. A melody whose pitches are all equal has a shuffled copy equal to itself and is never above it.
- "Above" means: higher transformation diversity, or equal diversity and lower motif edit distance.
- A refine that changes no note gives `kept` or `not_applicable` exactly as the original, never `lost`.
- Seed labels are free text (1..64 characters, unique); the seed number is reported as given.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Seed sensitivity (AC-1): for 2..64 labelled takes, report each of the five MG-267 metrics in registry order with the per-take raw value or unknown, the change from the first take (unknown when either is unknown), the range over the known values (unknown when fewer than one known), and `seed_sensitive` = range above 1e-12 or the known state differs between takes; a readable text names the seed-sensitive metrics. Errors: `development.takes.count`, `development.takes.label`.
- **FR-002**: Novelty split (AC-2): melodic novelty is the registered development.novelty_ratio raw value of the song; rhythmic novelty applies the same rule to the inter-onset interval sequence (share of four-interval windows at positions 1..n-4 whose inter-onset sequence occurred at no earlier position). Both are reported separately; no combined value exists. Unknown under the MG-267 rule (fewer than two windows).
- **FR-003**: Refine shuffle check (AC-3): for an original and a refined song, build each one's deterministic shuffled copy, decide `above` for each, and return the outcome `kept`, `lost`, `not_applicable` or `unknown` with a readable flag for `lost`.
- **FR-004**: No metric registry row is added and no existing metric value, normalisation or text changes; the stored values of the MG-267 metrics replay unchanged.
- **FR-005**: Each AC has a planted-fault test in which the MG-267 behaviour reverted to its passed state (one take only, one novelty only, no refine check) fails the oracle of the ask.
- **FR-006**: Read-only, offline and deterministic; the core stays Qt-free.

### Key Entities

- **Take**: label, seed, song.
- **Metric seed row**: metric id, per-take values, per-take changes, range, seed-sensitive flag.
- **Novelty split**: melodic novelty, rhythmic novelty, window count.
- **Refine shuffle check**: original above, refined above, outcome, flag text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted take set, every per-take value, change and range matches the worked numbers within 1e-12 and the seed-sensitive set is exactly the expected set.
- **SC-002**: Melodic novelty equals the registered value on all MG-267 fixtures with 0 mismatches; rhythmic novelty matches the worked value on the planted fixture.
- **SC-003**: The refine check gives the expected outcome on all four planted cases.
- **SC-004**: Each of the three planted faults is caught (3 of 3); the metric registry count and all existing metric values are unchanged.

## Assumptions

- The three reports are offered as an analysis API with a readable text line for each of the three surfaces (the candidate chooser, the variation report and the refine change report). Wiring them into the studio window and the refine CLI output is outside this id (a proposed follow-up), so no CLI command, schema or golden changes here.
- Non-goals: no quality judgement (more development is not better), no generation change, no change to how candidates are ranked.
- Offline; no provider call; no new dependency.
