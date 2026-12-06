# Feature Specification: Transposition equivariance of seven engines (MG-884)

**Feature Branch**: `feat/mg-882-809-theory-fixes-exp`

**Created**: 2026-12-06

**Status**: Draft

**Input**: Round 6 amendment followups1206 entry MG-884: the MG-715 engine metamorphic suite (`core.r6_mt_engines`)
records `transpose_equivariant` = fails for bi_contrary_to_lead, ii_guitar_voicing, ii_string_divisi, riser_build,
sa_beat_accents, vl_register_aware and xenakis_sieve. Each failure is fixed in the engine or documented as intended
with a declared, reasoned exemption that names the engine, the relation, the reason and the bound of the allowed
deviation, reviewed like code and listed in the suite's report.

## Clarifications

### Session 2026-12-06

Autonomous run: answers are documented lead defaults (reversible).

- Q: Does an exempt engine's row change its verdict from `fails` to something else? -> A: No. The exact verdict stays
  `fails` with its counterexample (honest record); the row gains an `exemption` object (reason, bound, bound verdict)
  and the suite passes only when that bound holds (FR-005).
- Q: Where does the exemption table live and who may extend it? -> A: In the engine suite's source, a fixed table of
  seven entries reviewed with the code; adding an entry is a code change with its own MG id (FR-001, Edge Cases).
- Q: What if no bound kind holds for an engine on the fixture cases? -> A: That engine is not exempted; the agent
  parks it and reports the measured deviation to the lead (an engine fix needs its own decision) (FR-002).
- Q: ii_guitar_voicing changes its note count and its per-beat voicing under transposition (it picks a fingerable
  voicing per key), so none of the three kinds holds; is it parked? -> A: No. It gets a fourth checked kind,
  `voicing`, that states what the engine promises: the same onsets, each onset's duration and velocity as the base,
  every pitch a chord tone of the moved chord sounding at that onset and inside the fixed instrument range [40, 76]
  (probe of 2026-12-06, plan research R1) (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No unexplained transposition failure (Priority: P1)

A reader of the metamorphic report (the lead, the paper's evidence pack) needs every `transpose_equivariant` failure to
be either gone or explained. After this feature the suite refuses any `fails` verdict of that relation that carries
no declared exemption, so a new failure in any engine cannot pass silently.

**Why this priority**: it is the acceptance line of MG-884.

**Independent Test**: `core.r6_mt_engines` passes; planting a `fails` verdict without exemption in a copy of the table
is refused.

**Acceptance Scenarios**:

1. **Given** the 292 catalog engines, **When** the suite runs, **Then** every `transpose_equivariant` verdict is
   `holds`, `not_declared` (drum engines, unchanged) or `fails` with an exemption whose bound holds.
2. **Given** an engine that fails exact transposition and has no exemption, **When** the suite runs, **Then** it
   reports `FAIL ... unexplained transpose_equivariant failure` and exits non-zero (planted self-test).

---

### User Story 2 - Each exemption is reasoned and bounded (Priority: P1)

Each of the seven engines keeps its musical design where pitch depends on absolute register (a fixed instrument
range, an absolute acoustic threshold, an absolute pitch sieve, a fixed guide or riser register, a velocity taken
from the absolute beat frequency). Its exemption states why and states a bound that the suite checks on every
transposed case: what must still match (onsets, durations, velocities, note count, pitch class) and what range the
pitches must stay in.

**Independent Test**: the report line of each exempt engine prints the reason and the bound and `bound holds`; a
planted bound violation is refused.

**Acceptance Scenarios**:

1. **Given** sa_beat_accents, **When** transposed by +3 and -5, **Then** onsets, durations, note count and pitches are
   exactly equivariant and only velocities differ, inside the engine's velocity formula range [30, 120].
2. **Given** an exemption whose bound does not hold for a case, **When** the suite runs, **Then** it reports the
   engine, the case and the first note outside the bound and fails.
3. **Given** an exemption for an engine whose exact equivariance holds, **When** the suite runs, **Then** it reports a
   stale exemption and fails (no engine keeps an exemption it does not need).

### Edge Cases

- A case that is inapplicable (a moved note outside MIDI 0..127) is not checked against the bound, as today.
- An engine error in a moved run stays a failure; an exemption never covers an error.
- No other engine gains an exemption; the exemption list is a fixed reviewed table of exactly seven entries.
- An exemption whose engine id is not in the catalog (renamed or removed engine) fails the suite as a table error.
- Engines not named here keep byte-identical results; their verdict rows do not change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The suite MUST carry a reviewed exemption table with exactly the seven named engines, each with relation
  `transpose_equivariant`, a reason sentence and a bound.
- **FR-002**: A bound MUST be one of four checked kinds: `velocity` (onsets, durations, count and pitches exactly
  equivariant; velocities inside a stated range), `pitch_class` (onsets, durations, velocities and count exact; every
  pitch equal to the moved base pitch modulo 12, within a stated number of octaves), `grid_range` (the same onsets,
  durations and velocities per onset as the base; every pitch inside a stated MIDI range, either fixed or the moved
  requested range), or `voicing` (the same set of onsets; every note at an onset has that onset's base duration and
  velocity; every pitch is a chord tone of the moved chord at its onset and inside a stated fixed range; used only
  where a voicing engine re-picks its chord shape per key). Each engine gets the tightest kind that holds on the
  fixture cases, in the order velocity (pitches exact), pitch_class, grid_range, voicing; the choice per engine is the
  probe evidence in plan research R1.
- **FR-003**: The suite MUST check the bound on every applied case of an exempt engine and report a violation with the
  engine, the shift and the first offending note.
- **FR-004**: The suite MUST fail on a `transpose_equivariant` `fails` verdict without exemption and on a stale
  exemption (the exact verdict of an exempted engine is not `fails`, that is exact equivariance holds on every applied
  case), each covered by a planted self-test.
- **FR-005**: The recorded verdict file MUST keep the honest exact-equivariance verdict (`fails` with its
  counterexample) and add, on the seven rows only, the exemption (reason, bound, bound verdict); all other rows stay
  byte-identical. The printed report MUST list every exemption.
- **FR-006**: No engine source changes (exemption route for all seven, see Assumptions); engine goldens unchanged.
- **FR-007**: The other metamorphic suites (`core.r6_mt_analyzers`, `core.r6_mt_export`) MUST keep their recorded
  files byte-identical.

### Key Entities

- **Exemption**: engine, relation, reason, bound kind, bound parameters; printed and recorded.
- **Bound verdict**: holds or fails, with the first violation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 unexplained `transpose_equivariant` failures among the 292 engines; exactly 7 exemptions, each with a
  holding bound.
- **SC-002**: 577 of the 584 rows (292 engines times two relations) of the engine verdict file and both other suites' files are unchanged.
- **SC-003**: Each planted defect (unexplained failure, stale exemption, bound violation) is refused.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(core\.r6_mt_engines|core\.r6_mt_analyzers|core\.r6_mt_export)$"`
  passes.

## Assumptions

- Reversible lead decision: all seven take the exemption route. Each output depends on absolute pitch by design
  (instrument range, acoustic threshold, absolute sieve, fixed register of a riser or hidden guide line, acoustic beat
  frequency); a fix would change the engines' outputs and goldens for no musical gain. A later feature may make
  bi_contrary_to_lead's hidden guide follow the requested range (new MG id).
- Qt-free core: the suite and engines stay in mg_core tests; no Qt.
