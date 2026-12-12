# Feature Specification: Band scope stated when whole-piece bands meet single-role targets

**Feature Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1272-mg-1272-band-scope-stated-when-whole-piece-bands-meet-single-role-ta`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1272 (Round 8 backlog, source group PG-48, keys G-21, G-22, R-IDEA-43600, CX008-0042, CX008-0020;
owner-started with Round 8, OD-R8-16). Scope: "When a whole-piece calibrated band is applied to a single-role target
(bass, drums or lead), the lab and diagnose output state the band's scope and warn." AC-1: bass-only brief with
calibrated:common_practice chord_tone_ratio prints scope=whole_piece and a warning [c02-style replay]. AC-2: drums-only
brief with calibrated:electronic syncopation prints the same warning [c03-style; fail: warning for bass only]. AC-3:
lead brief with calibrated:pop_rock pitch.range_semitones prints the same warning [c01-style; fail: warning only for
named roles]. AC-4: a whole-song target prints scope=whole_piece and no warning [whole-song brief; fail: warning on every
run]. Nearest passed: MG-273 (calibrated bands), MG-661, MG-627.

## Clarifications

### Session 2026-12-12

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Should the lab or the MCP evaluation tools carry the whole-song case (AC-4)? → A: The lab's shared scope rule,
  exposed in the lab header with a "material" argument (whole song or one role); the lab passes the candidate role, and
  the AC-4 test passes whole song. MCP tools are untouched in this feature (pinned tool catalog, another slot in
  flight); reversible agent decision, reported in the hand-back.
- Q: Where in the Markdown do the scope and warnings appear? → A: In the Targets table as a new `Scope` column
  (`scope=whole_piece` / `scope=as_stated`) and, below the table, one `Warning:` line per warned target; JSON gets
  `scope` per target and a `scopeWarnings` list (empty list when none).
- Q: Does a calibrated target in any role warn, including roles not named in the ACs (arpeggio, pad)? → A: Yes; every
  single-role material warns (FR-004); the planted "bass only" defect must fail on drums and lead.

## User Scenarios & Testing *(mandatory)*

MG-273's calibrated style bands are measured on whole pieces (all tracks together). The lab measures one track of one
role. A bass line's chord-tone ratio or a drum track's syncopation is not the same quantity as the whole piece's, so a
researcher comparing them must be told that the band's scope differs from the material's.

### User Story 1 - Scope stated and warned for single-role targets (Priority: P1)

Every lab target states its band scope: `whole_piece` for calibrated bands, `as_stated` for explicit bands. When a
whole-piece band is applied to single-role material (any role: bass, drums, lead or other), the report prints a warning
naming the target, the band's scope and the material's role.

**Why this priority**: AC-1..AC-3.

**Independent Test**: CTest `catalog.lab_band_scope` replays the c02, c03 and c01 briefs and checks each report states
`scope=whole_piece` for the calibrated targets and carries the warning with roles bass, drums and lead; its planted
defect (a warning rule that only fires for bass) must be detected on c03 and c01.

**Acceptance Scenarios**:

1. **Given** the c02 brief (bass, calibrated:common_practice `harmony.chord_tone_ratio`), **When** it is replayed,
   **Then** the report states `scope=whole_piece` for that target and warns that a whole-piece band was applied to
   single-role (bass) material.
2. **Given** the c03 brief (drums, calibrated:electronic `rhythm.syncopation`), **When** it is replayed, **Then** the
   same warning names drums.
3. **Given** the c01 brief (lead, calibrated:pop_rock `pitch.range_semitones`), **When** it is replayed, **Then** the
   same warning names lead.

---

### User Story 2 - No warning when scopes match (Priority: P1)

When a whole-piece band is applied to whole-song material, the scope is stated (`scope=whole_piece`) and no warning is
given. Explicit bands (`as_stated`) never warn.

**Why this priority**: AC-4; a warning on every run would be noise.

**Independent Test**: the same CTest checks the shared scope rule on a whole-song target (scope whole_piece, no
warning) and the c04 replay (explicit bands, no warning); the planted defect "warn on every run" must be detected.

**Acceptance Scenarios**:

1. **Given** a whole-song target with a calibrated band, **When** the scope rule is applied, **Then** it states
   `scope=whole_piece` and gives no warning.
2. **Given** the c04 brief (explicit bands, lead), **When** it is replayed, **Then** its targets state
   `scope=as_stated` and the report has no scope warning.

### Edge Cases

- A brief with both calibrated and explicit targets: only the calibrated ones warn, one warning per target.
- The warning never changes candidate values, ranks, success or promotion.
- The lab measures one track of one role in every cycle today; the whole-song case is reached through the shared scope
  rule, which whole-song measuring outputs use.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lab MUST define one shared scope rule: a band's scope is `whole_piece` for calibrated origins and
  `as_stated` for explicit ones; a warning is due exactly when the scope is `whole_piece` and the measured material is a
  single role.
- **FR-002**: The lab report JSON MUST carry `scope` on every target and a `scopeWarnings` list (one entry per warned
  target: metric, origin, scope, role).
- **FR-003**: The lab report Markdown MUST state each target's scope as `scope=<scope>` in a `Scope` column of the
  targets table and print one line per warning:
  `Warning: <metric> uses a whole-piece band (<origin>, scope=whole_piece) on single-role material (<role>); the band was
  measured on whole pieces, not on one <role> track.`
- **FR-004**: The rule MUST treat every role the same (bass, drums, lead and every other single role).
- **FR-005**: Committed cycle reports MUST be regenerated in the same change and reproduce byte for byte.
- **FR-006**: A check MUST verify AC-1..AC-4 and detect the planted defects "bass only" and "warn on every run"; it exits 0 when all hold and 1 otherwise, naming
  the failed expectation.

### Key Entities

- **Band scope**: target metric, origin, scope (whole_piece or as_stated).
- **Scope warning**: metric, origin, scope, material role.

## Success Criteria *(mandatory)*

- **SC-001**: The c01, c02 and c03 replays each carry the warning for each calibrated target (100%).
- **SC-002**: The whole-song case and the explicit-band c04 replay carry 0 warnings.
- **SC-003**: Both planted defects are detected in 100% of runs.
- **SC-004**: All eight committed cycles reproduce byte for byte.

## Assumptions

- "Diagnose output" in the scope is read as the lab's own report and the shared scope rule. The MCP evaluation tools
  (`evaluate.metrics`, `evaluate.diagnose`) are not changed here: their output schemas are pinned in the MCP tool
  catalog fixture and are in flight in another slot; adopting the shared rule there is follow-up work. Recorded as a
  reversible agent decision.
- "Whole-song brief" (AC-4) is the whole-song material case of the shared rule, since lab briefs always measure one
  role's track.
