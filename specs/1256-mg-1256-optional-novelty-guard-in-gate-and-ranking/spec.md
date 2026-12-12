# Feature Specification: Optional novelty guard in gate and ranking

**Feature Branch**: `feat/mg-1230-1257-ranking-auto`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1256: The revision gate and ranking may use an optional novelty/surprise guard, reported beside band deviation for each kept candidate. AC-1: studio auto result lists a novelty value per kept candidate and whether it decided selection [pass: planted pool with one novel candidate of equal constraint satisfaction / fail: band-centred selection with no novelty value]. Source group PG-32 (product, autonomy loop); source key G-09. Nearest: MG-764 (pass); development.novelty_ratio metric exists."

## Clarifications

### Session 2026-12-12

Autonomous run: each question resolved with the recommended default as a reversible lead decision.

- Q: Should novelty be a ranking term (weighted into the objective) or only a tie-break? → A: Only a tie-break after the equal loop objective; a weighted term would let novelty outrank constraint satisfaction, which the brief-first loop forbids.
- Q: How are two novelty values compared? → A: Exactly (the metric value as computed, no tolerance); equal values fall back to the MG-764 order (incumbent, then revision).
- Q: Is the novelty decision visible in the decision log? → A: Yes, through the existing select step reason (`better_novelty`); no new log fields, so the MG-762 record schema is unchanged.
- Q: Which melody line does novelty read? → A: The line the registered metric `development.novelty_ratio` defines (its own line rule); the guard does not choose a track.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Novelty breaks a tie between equally satisfying candidates (Priority: P1)

A person runs `studio auto run ... --novelty-guard on`. When the autonomous loop's archive selector (MG-764) compares
candidates that satisfy the same number of hard checks with the same guard violations and the same Chebyshev
deviation, it prefers the one with the higher novelty value (the registered metric `development.novelty_ratio`: the
share of four-interval figures heard for the first time) instead of keeping the band-centred incumbent by default.

**Why this priority**: without it two equally valid songs are decided by revision order only, and the loop drifts to
the most repetitive, band-centred song.

**Independent Test**: CTest `core.r8_auto_novelty_guard` builds a planted pool (the current song and one novel pool
candidate with equal hard-check results) and runs the archive selector with the guard on and off.

**Acceptance Scenarios**:

1. **Given** a planted pool where the current song and a pool candidate have equal satisfied checks, guard violations
   and Chebyshev deviation, and the pool candidate has the higher novelty, **When** the selector runs with the novelty
   guard on, **Then** the pool candidate is staged with reason `better_novelty`, and every kept archive entry lists its
   novelty value and `novelty_decided` true for the entry whose place was decided by novelty.
2. **Given** the same pool with the guard off (the default), **When** the selector runs, **Then** the current song is
   kept (reason `not_better`) and no novelty value is reported (MG-764 behaviour). This guard-off run is the planted
   failure: the assertion "the novel candidate was staged with a novelty value" is evaluated on it and must be false,
   which the check requires (the band-centred selection is detected).

---

### User Story 2 - The studio auto result lists novelty per kept candidate (Priority: P1)

With `--novelty-guard on`, the `studio auto run` result has an `archive` list: one row per kept archive candidate with
its revision, satisfied/total hard checks, Chebyshev deviation, novelty value (null when unknown) and
`novelty_decided`, plus `novelty_guard: "on"` and `selection_decided_by_novelty` (true when any stage in the run was
chosen by novelty).

**Why this priority**: the AC names the studio result; agents read it headlessly.

**Independent Test**: CTest `cli.r8_auto_novelty_guard` runs `studio auto run` offline on the frozen song with
`--novelty-guard on`, `off`, absent and an invalid value.

**Acceptance Scenarios**:

1. **Given** a project and the frozen song, **When** `studio auto run --provider offline --plan SONG --novelty-guard on`
   runs, **Then** exit 0 and `result.archive` has at least one row, each with a `novelty` key and a boolean
   `novelty_decided`, and `result.novelty_guard` is `on`.
2. **Given** the same run without the flag, **When** it runs, **Then** the result has no `archive`, `novelty_guard` or
   `selection_decided_by_novelty` key (the result is as before).
3. **Given** `--novelty-guard maybe`, **When** it runs, **Then** exit 2 with `studio.usage.novelty_guard` and nothing is
   written.

### Edge Cases

- Novelty unknown (fewer than 5 intervals in the melody line): reported null; an unknown novelty never wins a tie
  against a known one, and two unknowns fall back to the MG-764 order (incumbent, then revision).
- The guard never overrides the hard-check order: more satisfied checks, fewer guard violations or a lower Chebyshev
  deviation still win regardless of novelty.
- The recurrence guard and near-duplicate rejection (MG-764) run before novelty and are unchanged.
- Greedy arm and other selectors: the flag applies to the archive selector of the `loop` arm only; other arms ignore it
  and still report `novelty_guard`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The archive selector MUST accept an optional novelty guard setting, off by default.
- **FR-002**: With the guard on, candidates with an equal loop objective (satisfied hard checks, guard violations,
  Chebyshev deviation) MUST be ordered by novelty descending (known before unknown) before the incumbent and revision
  tie-breaks.
- **FR-003**: With the guard on, a pool candidate with an equal objective and strictly higher known novelty than the
  current song MUST be staged, with selection reason `better_novelty`.
- **FR-004**: With the guard on, every kept archive entry MUST report its novelty value (or null) and whether novelty
  decided its place (`novelty_decided`): true exactly when at least one candidate with an equal loop objective was
  ordered behind the entry and has a different novelty (one of them unknown counts as different), so without the guard
  their order could differ.
- **FR-005**: `studio auto run` MUST accept `--novelty-guard on|off` (absent = off) and, when given, add `archive`,
  `novelty_guard` and `selection_decided_by_novelty` to the result; other values exit 2 `studio.usage.novelty_guard`.
- **FR-006**: With the guard off or absent, the archive order, selection, archive JSON and the studio result MUST be
  unchanged (MG-764 and MG-767 checks unchanged).
- **FR-007**: Novelty is the registered metric `development.novelty_ratio` read from the candidate song; it is reported
  as a measurement, never called musical quality.

### Key Entities

- **Archive settings**: gains the novelty guard flag.
- **Archive entry**: gains novelty (optional number) and novelty_decided (boolean), serialised only with the guard on.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted pool, the guard-on run stages the novel candidate (1 of 1) and the guard-off run keeps the
  current song.
- **SC-002**: 100% of kept archive entries in guard-on results carry a novelty key and a novelty_decided flag.
- **SC-003**: MG-764 (`core.r6_auto_select_*`) and MG-767 (`cli.r6_auto_*`) checks pass unchanged.

## Assumptions

- "Revision gate" here is the loop's select step (the MG-764 archive after the MG-758 re-check); the re-check itself is
  unchanged.
- "Band deviation" is reported by the loop as the Chebyshev worst shortfall (MG-761 objective); novelty is listed beside
  it.
- Offline and mock only; no provider contact.
