# Feature Specification: MG-753 quantisation guard checks onsets only (MG-756 red team B2)

**Feature Branch**: `feat/mg-885-785-seam-chain` (spec directory `specs/885-mg-885-mg-753-quantisation-guard-checks-onsets-only`)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-885: the MG-753 FR-023 quantisation guard counts a note as off-grid when its onset or its
end is off the PPQ/4 and PPQ/6 grids, so articulation lengths such as 230 ticks mark every R6-004 song
`diagnostic_unquantised` although every onset is on the grid; this excludes all 24 songs from E17 (MG-756 red team B2).
Lead decision 2026-12-06 (reversible, conservative): the guard checks onsets only, after the theory-definitions version 2
`pre/1` onset snap; note ends no longer count; version 1 results stay byte-identical; the report records which guard rule
ran; the seam metrics select the version 2 guard (seam deviation 2, owner-approved 2026-12-06)."

## Context

- MG-753 (recorded, pass) implemented the located harmony and cadence checkers. Its FR-023 quantisation guard puts a
  song in the diagnostic scope `diagnostic_unquantised` when any voice note has an onset **or an end** off the PPQ/4 and
  PPQ/6 grids. Findings of a song in that scope are diagnostic, never verdicts.
- MG-756 (seam metrics, frozen before the boundary-aware engines) reads the realised cadence report's scope as
  `cadence_scope`. Its consumer rule keeps `diagnostic_unquantised` boundaries out of E17 primaries. The MG-756 blind red
  team (finding B2) showed that all 24 R6-004 songs are `diagnostic_unquantised` only because note ends are off the grid
  (articulated durations such as 230 ticks at PPQ 480); every onset is on the grid.
- The research deviation log (Paper v2, E17 primary row of 2026-12-06, item 6, and the seam-contract row) fixes the E17
  scope rule before any E17 run: onsets only, with the theory-definitions version 2 `pre/1` onset snap; off-grid note
  ends alone never put a song out of scope. The seam contract (`seam-metrics.md`) already states this rule and names
  MG-885 as the change that implements it.
- Theory-definitions version 2 (`contracts/theory-definitions-v2.md`, MG-874) defines `pre/1`: each onset within PPQ/16
  ticks (30 at PPQ 480) of a PPQ/4 or PPQ/6 grid point moves to the nearest such point (PPQ/4 first on a tie); input that
  stays off the grid after `pre/1` is reported as diagnostic.
- The checker's code is in the frozen seam code map (MG-756 deviation 1). Any change to it needs a seam deviation entry.
  The owner approved this change as seam deviation 2 on 2026-12-06 ("approve both deviations").

## Clarifications

### Session 2026-12-06

Autonomous run: each question resolved with the recommended default (reversible lead decisions).

- Q: What value does a report carry to say which guard ran? → A: `quantisation_guard: "v2_onset_pre1"` in version 2 reports; version 1 reports carry no field (absence means the MG-753 version 1 guard), so version 1 bytes do not move.
- Q: Does the version 2 guard apply to the chord-map report as well as the realised report of the same run? → A: Yes; both reports of one checker run use the selected guard and both record it.
- Q: Does the seam report schema change? → A: No; `mg.seam_report/2` gains the additive field `cadence_quantisation_guard` (value `v2_onset_pre1`), and `cadence_theory` stays "v1".
- Q: Does `studio theory check` or any other CLI get a guard option? → A: No; out of scope. CLI and MG-757 exports keep the version 1 default; only the seam metrics select version 2.
- Q: Is the snap window inclusive? → A: Yes; an onset exactly PPQ/16 ticks from a grid point is on the grid ("within PPQ/16 ticks").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Articulated songs stay in cadence scope (Priority: P1)

A researcher runs the realised-notes cadence checker with the version 2 quantisation guard on a song whose note onsets
are on the grid but whose notes are articulated shorter than the grid step (for example 230-tick notes at PPQ 480). The
song is judged by its onsets, so it is not put in the diagnostic `diagnostic_unquantised` scope and its cadence findings
can enter the E17 primary.

**Why this priority**: without it, every R6-004 song is excluded from E17 and the experiment has no eligible song.

**Independent Test**: build a fixture with on-grid onsets and 230-tick note ends, run the checker with the version 2
guard, and read the report's scope.

**Acceptance Scenarios**:

1. **Given** a song whose voice notes all start on PPQ/4 grid points and last 230 ticks at PPQ 480, **When** the cadence
   checker runs with the version 2 guard, **Then** the realised report's scope is not `diagnostic_unquantised`, its
   off-grid note count is 0 and the report states that the version 2 onset-only guard ran.
2. **Given** each of the 24 R6-004 songs (tests/fixtures/r6/main/songs) compiled without humanising, **When** the cadence
   checker runs with the version 2 guard, **Then** none of them is flagged `diagnostic_unquantised`.
3. **Given** a song with an onset 3 ticks after a grid point (inside the `pre/1` snap window of PPQ/16), **When** the
   version 2 guard runs, **Then** that onset counts as on the grid.

---

### User Story 2 - Genuinely unquantised input is still flagged (Priority: P1)

A researcher runs the same checker on a song where some onset sits off the grid beyond the `pre/1` snap window. The guard
still puts the song in `diagnostic_unquantised`, so performed or humanised input never silently becomes a verdict.

**Why this priority**: the guard exists to keep unquantised input out of verdicts; the fix must not open that door.

**Independent Test**: a planted fixture with one onset 40 ticks off every PPQ/4 and PPQ/6 grid point at PPQ 480.

**Acceptance Scenarios**:

1. **Given** a song with one voice-note onset farther than PPQ/16 from every PPQ/4 and PPQ/6 grid point, **When** the
   version 2 guard runs, **Then** the scope is `diagnostic_unquantised`, `diagnostic_unquantised` is among the scope flags
   and the off-grid note count is 1.
2. **Given** a song with an onset exactly PPQ/16 from the nearest grid point, **When** the version 2 guard runs, **Then**
   the onset counts as on the grid (the snap window is inclusive, matching "within PPQ/16 ticks").

---

### User Story 3 - Version 1 results do not move (Priority: P1)

Existing users of the checker (MG-753 tests, `studio theory check`, MG-757 exports) and recorded evidence keep their
results: the version 1 guard (onsets and ends on the grid, no snap) stays the default, and every version 1 report is
byte-identical to the report before this change.

**Why this priority**: MG-753 is recorded; its evidence and the hashes of its reports must not change (cycle-time rule 8).

**Independent Test**: the existing MG-753 checker tests with their stored expected reports, plus a test that the default
options give the same report bytes as explicit version 1.

**Acceptance Scenarios**:

1. **Given** any composition, **When** the checker runs with default options, **Then** the report bytes equal those of
   explicit version 1 options and carry no guard field.
2. **Given** the MG-753 test suite, **When** it runs after this change, **Then** it passes unchanged.

---

### User Story 4 - Seam reports follow the E17 scope rule under a recorded deviation (Priority: P1)

The seam metrics (MG-756) run the cadence checker with the version 2 guard, so each seam report's `cadence_scope` follows
the E17 onset-only rule and says which guard ran. Because the checker and seam code are frozen, the change is recorded as
seam deviation 2 in `seam-metrics.frozen.json`, chained from deviation 1, with the new code-map hashes, the new fixture
report hash, an E17 reference and the owner's approval; the freeze check accepts the record and still refuses it when the
owner approval is removed.

**Why this priority**: E17 reads the seam reports; a checker-only change would leave the seam reports excluding every song.

**Independent Test**: `governance.r6_seam_contract_frozen` and `core.r6_seam_metrics`.

**Acceptance Scenarios**:

1. **Given** the freeze record with deviation 2, **When** the freeze check runs, **Then** the chain (frozen hash ->
   deviation 1 -> deviation 2) is verified, the contract and every code-map file hash match, and the check passes.
2. **Given** the same record with deviation 2's owner approval replaced, **When** the freeze check evaluates it against
   MG-760's start time, **Then** it is refused.
3. **Given** a seam report of any song, **When** it is written, **Then** it states the guard rule that set `cadence_scope`.

### Edge Cases

- PPQ not divisible by 16 (or by 4 or 6): the grid steps and snap window use integer division as the version 1 guard does;
  a zero step disables that grid; a zero snap window means exact grid points only.
- A tie between a PPQ/4 point and a PPQ/6 point at equal distance: either counts as on the grid for the guard; the snap
  helper returns the PPQ/4 point first (definitions rule).
- Zero-duration notes: counted by the guard as before (the guard reads every voice note of a voice track).
- Onsets before the first grid point or negative ticks: distance is computed to the nearest grid point with the same
  integer arithmetic; no special case.
- A song that is both polyphonic and unquantised: scope precedence is unchanged (`diagnostic_unquantised` first).
- Note ends: never counted by the version 2 guard, however far off the grid.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The cadence checker options MUST let a caller select the quantisation guard by theory-definitions version:
  version 1 (default) or version 2.
- **FR-002**: The version 1 guard MUST stay exactly as in MG-753: a voice note is off-grid when its onset or its end is
  not on a PPQ/4 or PPQ/6 grid point.
- **FR-003**: The version 2 guard MUST judge each voice note by its onset only: the onset is on the grid when the `pre/1`
  onset snap moves it to (or leaves it on) a PPQ/4 or PPQ/6 grid point, i.e. when it lies within PPQ/16 ticks (inclusive)
  of such a point; note ends MUST NOT count.
- **FR-004**: The `pre/1` onset snap MUST be one reusable, documented function of the theory library that returns the
  snapped tick (nearest grid point, PPQ/4 first on a tie) or "no snap" when the onset is farther than PPQ/16 from every
  grid point, so MG-877's version 2 checkers reuse it.
- **FR-005**: Reports produced with the version 1 guard MUST be byte-identical to the reports before this change (no new
  field); reports produced with the version 2 guard (realised and chord-map) MUST record the guard rule that ran as
  `quantisation_guard: "v2_onset_pre1"`.
- **FR-006**: Scope flags and scope precedence MUST otherwise stay as in MG-753 (only which notes count as off-grid
  changes).
- **FR-007**: The seam metrics MUST run the cadence checker with the version 2 guard and MUST record the guard rule in
  each seam report as `cadence_quantisation_guard: "v2_onset_pre1"` (schema stays `mg.seam_report/2`, `cadence_theory`
  stays "v1"); the seam contract MUST describe this. No CLI gains a guard option.
- **FR-008**: The freeze record MUST gain seam deviation 2: date, recorded_utc (UTC), reason (MG-885, red team B2),
  old = deviation 1's `new` (0b3d19f9...), new = the amended contract's sha256, the full code map of the measure with the
  new hashes, the new `fixture_reports_sha256`, an `e17_reference` to an existing file under docs/lab/ and `approved_by`
  starting with "owner" that names the owner's 2026-12-06 approval of both deviations and states that deviation 2 is
  the MG-885 onset-only guard.
- **FR-009**: `governance.r6_seam_contract_frozen` MUST pass with its rules unchanged and MUST gain self-test cases: the
  real two-entry record passes against MG-760's start, and the same record with only deviation 2's owner approval
  removed is refused; the expected self-test count in its pass expression MUST be updated.
- **FR-010**: The change MUST stay in the Qt-free core (no Qt, no network, deterministic).
- **FR-011**: The MG-756 red-team dispositions entry B2 MUST be updated from "deferred: MG-885" to fixed with the MG-885
  commit(s).

### Key Entities

- **Quantisation guard version**: 1 (onset and end, exact grid) or 2 (onset only, `pre/1` snap); selected per checker run.
- **Guard rule record**: the `quantisation_guard` value in a version 2 cadence report and in seam reports.
- **Seam deviation 2**: the freeze-record entry that carries the new contract hash, code map, fixture report hash, E17
  reference and owner approval.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 24 of 24 R6-004 songs are not `diagnostic_unquantised` under the version 2 guard (before the change all
  24 were flagged); measured by `core.r6_seam_metrics`.
- **SC-002**: The planted off-grid-onset fixture is `diagnostic_unquantised` under both guards; the 230-tick-end fixture
  is in scope under version 2 and flagged under version 1; measured by `core.r6_theory_cadence_checker`.
- **SC-003**: 100% of version 1 checks give byte-identical reports: the MG-753 tests pass unchanged and default options
  equal explicit version 1 on every test composition.
- **SC-004**: `ctest -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller|core\.r6_seam_metrics|governance\.r6_seam_contract_frozen)$"`
  passes, the freeze check reporting 53 self-test cases.

## Assumptions

- Reversible lead decision (2026-12-06): the guard is selected by a definitions-version option rather than by switching
  the whole checker to theory version 2; only the guard changes. The seam report keeps `cadence_theory` "v1" (the cadence
  rules are still version 1) and adds the guard record. MG-877 implements the remaining version 2 rules and reuses the
  snap helper.
- The seam metrics file (`metric_seam.cpp`) selecting the version 2 guard is part of the owner-approved deviation 2
  ("Deviation 2 (MG-885) holds the quantisation scope: note onsets only, with v2 pre/1 snapping"); no other seam change
  is made.
- The R6-004 songs are compiled without humanising (MGL compile), as E17 scores the unhumanised realisation (M4a).
- Evidence logs: the CTest logs of the named tests in the build tree (build/windows-msvc-ninja/Release/Testing).
- Privacy and network: no provider, no network, no resend; the checker is offline analysis only.
