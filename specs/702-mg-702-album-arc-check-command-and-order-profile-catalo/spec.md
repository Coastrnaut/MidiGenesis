# Feature Specification: Album arc check command and order-profile catalogue

**Feature Branch**: `feat/mg-702-765-album-arc` (group branch; feature MG-702, research id R6-057)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-702 (R6-057) Album arc check command and order-profile catalogue. Why: theme T13
(Album structure); informs paper reasons C18-R1, C18-R3 (moves no claim reason). Who: people and agents using the
MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: an album order is scored against every alternative
order under an explicitly named profile, scriptable from the studio CLI (C18-R1, C18-R3); E31 uses it for its
order-percentile secondaries. Acceptance: the command reports observed score, percentile and the number of orders
compared for fixture albums with known best and worst orders; without `--order-profile` it reports `no profile chosen`
with exit 0 and runs no arc test; the catalogue hash is recorded and a governance check fails if it changes after a
registered run; output is byte-identical on rerun. Failure that must be detectable: an arc result is reported without a
named profile, the percentile ignores some orders, or the catalogue changes after a registered run without a deviation
entry."

## Context

MG-695 made the album order profile an explicit choice and added an arc baseline: the album order's score under a named
profile against every other order of the same tracks (all orders up to 8 tracks, a seeded sample above). That baseline
is only reachable from code today. Experiment E31 needs it from the scriptable studio CLI, and the profiles it may use
must be written down and frozen before any album experiment runs, so a result cannot be produced under a profile that
was changed afterwards. This feature ships `midigenesis_ws studio album arc` and the frozen order-profile catalogue
with its governance check. It runs no experiment and adds no scoring rule.

## Clarifications

### Session 2026-12-06

- Q: Does the command use an LLM? → A: None; offline engines only.
- Q: How does this feature relate to E31? → A: E31 (R6-104) owns the album-loop question and the B-vs-C contrast; it
  calls this command for the percentile of the chosen order (arm A) and of arm B's classic-v1 order. This feature runs
  no experiment.
- Q: How is the order profile chosen? → A: Explicit parameter, no default; `classic-v1` is defined in the frozen
  catalogue.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Score an album order against all other orders under a named profile (Priority: P1)

An experiment runner or agent has an album in a song workspace and asks, under a named order profile, how the album's
current track order scores and where it ranks among all orders of the same tracks.

**Why this priority**: it is the behaviour E31 calls (acceptance line 1).

**Independent Test**: `cli.r6_studio_album_arc`.

**Acceptance Scenarios**:

1. **Given** a fixture album of six tracks whose planned energies rise strictly from track 1 to track 6 (each step
   larger than the album margin), stored in that rising order, **When** a person runs
   `midigenesis_ws studio album arc --project P --order-profile rise-v1 --json`, **Then** the exit code is 0, the
   result names profile `rise-v1` and its rule, reports observed score 0, 720 orders compared, method `exhaustive`,
   and a percentile of at least 99.
2. **Given** the same tracks stored in falling order, **When** the same command runs, **Then** the observed score is 5
   (the worst possible), 720 orders are compared and the percentile is at most 1.
3. **Given** a fixture album of nine tracks, **When** the command runs with a profile, **Then** the method is
   `sampled`, 10,000 orders are compared, the seed is reported, and the report says the orders were sampled.
4. **Given** any album and profile, **When** the command runs twice, **Then** the two JSON outputs are byte-identical.
5. **Given** the score distribution in the report, **When** its order counts are summed, **Then** the sum equals the
   number of orders compared (no order is left out of the percentile).

---

### User Story 2 - No profile chosen means no arc test (Priority: P1)

A person runs the arc command without naming a profile. Nothing is scored and the report says so.

**Why this priority**: an arc result must never appear without a named profile (failure line).

**Independent Test**: `cli.r6_studio_album_arc`.

**Acceptance Scenarios**:

1. **Given** an album, **When** `studio album arc --project P --json` runs without `--order-profile`, **Then** the exit
   code is 0, `result.outcome` is `no_profile_chosen`, the result carries the text `no profile chosen`, and it contains
   no score, percentile, distribution or order count.
2. **Given** an album that stores an `order_profile` of its own, **When** the command runs without `--order-profile`,
   **Then** the outcome is still `no_profile_chosen` (only the explicit option chooses a profile) and the stored name is
   shown for information as `album_order_profile`.
3. **Given** `--order-profile no-such-profile`, **When** the command runs, **Then** it fails with error code
   `ws.album.order_profile` and the exit code of that code in the studio exit table, and no score is printed.
4. **Given** a workspace without an album, **When** the command runs, **Then** it fails with `ws.album.none` (exit 7),
   as `studio album check` does.
5. **Given** the Qt-free host `midigenesis_studio_core` with `--input SONG`, **When** `studio album arc` runs, **Then**
   it is refused because album commands need a persistent project, as for the other album commands.

---

### User Story 3 - The order-profile catalogue is frozen before any album experiment (Priority: P1)

The order-profile catalogue (every profile name with its written scoring rule, `classic-v1` included) is published as a
contract. Its sha256 is recorded in a freeze record. A governance check fails when the catalogue text changes without a
deviation entry, when an album experiment was registered as run before the freeze record, or when the catalogue and the
profiles the program accepts disagree.

**Why this priority**: the failure line names a catalogue changed after a registered run.

**Independent Test**: `governance.r6_order_profiles_frozen`.

**Acceptance Scenarios**:

1. **Given** the committed catalogue and freeze record, **When** the governance check runs, **Then** it passes and
   prints the accepted sha256.
2. **Given** a catalogue whose text differs from the recorded sha256 and no deviation entry names the new hash,
   **When** the check runs, **Then** it fails (self-test case).
3. **Given** a complete deviation entry (date, reason, old hash, new hash, experiment reference) naming the new hash,
   **When** the check runs, **Then** it passes (self-test case); an incomplete entry fails (self-test case).
4. **Given** a registered result of an album experiment (E31 or E32) whose manifest was written before the freeze
   record, **When** the check runs, **Then** it fails (self-test case).
5. **Given** a profile name in the catalogue that the program does not accept, or a program profile missing from the
   catalogue, **When** the check runs, **Then** it fails (self-test case).

### Edge Cases

- An album with no tracks: 0 orders are compared and the percentile is null (never 0 and no division by zero); an
  album of 1 track compares 1 order, which ties with itself, so its percentile is 50.
- An album of exactly 8 tracks is still enumerated exhaustively (40,320 orders); 9 or more are sampled.
- `--seed` given: the sampled method uses it and reports it; without it the frozen default seed 20261203 is used.
- `--album TOKEN` names an earlier album revision; an unknown token fails with `ws.album.token`.
- Tracks without a song version are scored from their planned readings, as `studio album check` does, and each track
  entry says whether it was measured or planned.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis_ws studio album arc` MUST accept `--order-profile NAME`, `--album TOKEN` (an album revision
  token; default the album head), `--seed N` and `--json`, follow the studio envelope `mg.studio.cli/1` and appear in
  the command catalogue (`studio --help --json`) with a closed parameter schema, an output schema, outcomes
  `scored` and `no_profile_chosen`, side effect `read` and examples.
- **FR-002**: With a profile, the result MUST report the profile name and its rule, the observed order (track ids), the
  observed score, the number of orders compared, the method (`exhaustive` up to 8 tracks, `sampled` with 10,000 seeded
  orders above), the seed, the score distribution (score -> order count), the best and worst scores, and the
  percentile, using the MG-695 arc baseline and profiles without any scoring rule of its own.
- **FR-003**: The percentile MUST be 100 x (orders scoring worse + half the orders scoring equal, the observed order
  included) / orders compared, where a lower score is better; the distribution's counts MUST sum to the number of
  orders compared.
- **FR-004**: Without `--order-profile` the command MUST exit 0 with `result.outcome` `no_profile_chosen`, the note
  `no profile chosen`, and no score, percentile, distribution or order count; an album's stored `order_profile` never
  substitutes for the option.
- **FR-005**: An unknown profile MUST fail with `ws.album.order_profile`; a missing album with `ws.album.none`; an
  unknown album token with `ws.album.token`; no new error code or exit code is introduced (R6-061 table).
- **FR-006**: The JSON output MUST be byte-identical on rerun with the same inputs (and seed).
- **FR-007**: The order-profile catalogue MUST be published at
  `docs/lab/engineering/rounds/round6/contracts/order-profiles.md`, listing every profile the program accepts with its
  scoring rule, the percentile rule, the enumeration limit, the sample size and the default seed.
- **FR-008**: A freeze record beside the catalogue MUST hold the catalogue sha256, the time it was recorded, the album
  experiments it guards (E31, E32) and a deviation list; `governance.r6_order_profiles_frozen` MUST fail when the
  catalogue hash is neither the frozen hash nor the last complete deviation's new hash, when a registered result of a
  guarded experiment predates the freeze record, or when catalogue and program profile names differ; it MUST include
  self-test cases that plant each failure.
- **FR-009**: The command MUST be offline: no provider, no network, no process launch; it reads the workspace and writes
  nothing. Its output and the evidence carry no credentials, no personal data and no local paths (track ids, album
  token and numbers only). The Qt-free core is not changed by this feature.
- **FR-010**: The studio command catalogue (`docs/lab/reference/cli/command-catalog.md`) and the studio action audit
  MUST be regenerated to include the command.
- **FR-011**: Evidence: the named tests' logs and the catalogue sha256 go under `.autonomy/evidence/MG-702/`; the test
  line is `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_album_arc|governance\.r6_order_profiles_frozen)"`.

### Key Entities

- **Order profile**: a name and a written scoring rule over the track readings in a given order; lower is better.
- **Arc baseline report**: profile, rule, observed order and score, orders compared, method, seed, distribution,
  best/worst score, percentile.
- **Order-profile freeze record**: catalogue sha256, recorded time, guarded experiments, deviation entries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the rising six-track fixture under `rise-v1` the report shows score 0, 720 orders and percentile
  >= 99; for the falling fixture score 5, 720 orders and percentile <= 1.
- **SC-002**: For every report the distribution counts sum to the orders compared (100% of orders accounted for).
- **SC-003**: Two runs of each fixture command give byte-identical output (0 differing bytes).
- **SC-004**: Without a profile, 0 score fields appear and the exit code is 0.
- **SC-005**: Each of the 5 planted governance failures is detected by the self-test, and the real catalogue passes.

## Assumptions

- The album lives in a song workspace project; album commands need a persistent store, so the command runs only on
  `midigenesis_ws` (the Qt-free host refuses it like the other album commands).
- `--album` takes an album revision token, because a workspace holds one album; the prompt's `--album <id>` is read
  that way (reversible lead decision).
- The profiles are the three MG-695 profiles (`classic-v1`, `rise-v1`, `arch-v1`); this feature adds none.
- A "registered run" of an album experiment is a result folder `results/E-31/` or `results/E-32/` with a manifest
  under docs/lab/engineering/rounds/round6/results/.
- Offline only, zero outbound connections, 0 USD.
