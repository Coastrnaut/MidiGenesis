# Feature Specification: `studio lab seam-table` (E17 per-boundary seam rows with the realisation checks)

**Feature Branch**: `feat/mg-920-923-analysis-outputs` (spec directory `921-mg-921-studio-lab-seam-table`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-921, Round 7 group G4 (analysis outputs), engineering amendment `round7pre1206` (owner direction
2026-12-06: execute all of Round 7 before the freeze). New `studio lab seam-table --input PLAN --seeds ... --mode
default|boundary-aware` returning per-boundary rows (section pair, seed, PAC, IAC, HC from cadence_subtype, defined,
density per bar, realised_ok) with the unhumanised realisation and note-identity checks of the E17 pre-run rows,
replacing scripts/experiments/e17/analysis.py `realise`, `boundary_rows`, `density`, `bar_of` and `seed_values`. E17
pinned behaviour: mg766_differs is null with its reason when the build has neither a transition-off mode nor
transition_counts (chore C14), never 0. Acceptance (round7-plan.md G4): rows equal e17 on dev plans; a build without
transition_counts gives mg766_differs null with the reason (pinned test); a realisation that fails the note-identity
check is voided as e17 does; humanize false and groove 0 are asserted; `core.r7_seam_table`, `cli.r7_seam_table` and
`core.r7_seam_table_mg766_null` pass.

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md: never stop to ask); each answer is the documented default, a reversible lead decision.

- Q: Does the command write the realised SMF files E17 keeps? -> A: No; it is read-only and reports the SMF sha256 the snapshot route would write; keeping songs stays a `studio snapshot` call of the step list (FR-001, FR-009).
- Q: How is the default user realisation obtained? -> A: A second independent realisation of the same plan, seed and mode (the MGL route never humanises), compared by per-track identity hashes (FR-003).
- Q: Which voice-separation key decides sep1? -> A: `cadence_voice_separation` (or the scope flags), as chore C21 fixes in e17; the difference from pre-C21 e17 is reported, not hidden (Edge Cases, FR-012).
- Q: Does the command compute a transition-off comparison when it cannot? -> A: No; with no transition-off mode and no transition_counts, mg766_differs is null with the C14 reason (FR-005).
- Q: How many seeds per call? -> A: 1 to 64 unique positive seeds; more are refused with exit 2 (User Story 2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Seam rows and checks of one plan per seed (Priority: P1)

The E17 step list (after migration MG-932) or a researcher passes one MGL plan, the seeds and the engine mode to
`studio lab seam-table` and reads, per seed, the E17 record: the realisation checks and one row per section boundary,
instead of running three studio calls and the SMF density code in Python per (plan, seed, mode).

**Why this priority**: E17's primary (cadence hit rate at boundaries, boundary-aware minus default) and its secondaries
are computed from these rows; the E17 migration cannot move without them.

**Independent Test**: Run e17 `realise` and `seed_values` through the real studio on a development plan and compare
every field with the command's record.

**Acceptance Scenarios**:

1. **Given** a development plan, seeds and a mode, **When** the command runs, **Then** each seed's record equals e17
   `realise(...)` (smf_sha256, assert_ok, notes_sha256, smf_notes_match, identity_same, identity_check, overlap_rewrites,
   scope, default_scope, boundary rows, metrics, transition_counts, track_notes, transition_fallback, density_problems,
   mg766_differs, mg766_reason) and its `summary` equals e17 `seed_values(record)`.
2. **Given** `--mode boundary-aware` on this build, **Then** every record has mg766_differs null and mg766_reason "no
   transition-off mode and no transition_counts on this build", never false.
3. **Given** a realisation that is humanised or grooved, **Then** assert_ok is false; **given** a default user
   realisation whose notes differ in pitch sequence, **Then** identity_same is false (E17 voids the song).
4. **Given** the same call twice or on either host, **Then** the result bytes are identical.

---

### User Story 2 - Refusals (Priority: P2)

1. **Given** no `--input`, **Then** exit 2 (`studio.usage.input`); an input that is not an MGL plan, exit 2
   (`studio.usage.input_format`).
2. **Given** no `--seeds`, an empty, non-numeric, zero, repeated or over-long list (more than 64), **Then** exit 2
   (`studio.usage.seeds`).
3. **Given** a `--mode` other than default or boundary-aware, **Then** exit 2 (`studio.usage.mode`).
4. **Given** a plan that does not compile at a seed, **Then** exit 5 (`studio.validation.plan`).
5. **Given** a plan file that cannot be read, **Then** exit 3 (`studio.io.input`).

### Edge Cases

- A plan with one section: no boundary row; summary rate and undefined are null, n is 0.
- A boundary whose cadence subtype is null: hit 0, defined false (counted in the denominator, E17 ruling B1).
- A subtype other than PAC, IAC, HC (for example PC or DC): hit 0, defined true (ruling B3).
- The seam report's density step disagrees with the step recomputed from the SMF by more than 1e-9: the row keeps null
  density steps and the problem text is listed in density_problems (as e17 does).
- No notes in either bar around a boundary: the relative step is undefined; when the seam report also gives no step,
  the signed and absolute steps are 0, otherwise the disagreement is a density problem.
- sep1: true when the seam report's `cadence_voice_separation` is "sep/1" or its scope flags hold "sep/1" (chore C21:
  pre-C21 e17 reads a `voice_separation` key the report never emits).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command MUST realise the plan (`--input`) at every seed of `--seeds` in the engine mode `--mode`,
  exactly as `studio snapshot --input PLAN --seed S --engine-mode M --humanize off --groove 0` does, and report per
  seed one record with seed, engine_mode, realisation {source, seed, engine_mode, humanize, groove, notes_sha256},
  smf_sha256 of the SMF that snapshot would write, and the fields of FR-002..FR-006.
- **FR-002**: Boundary rows MUST equal e17 `boundary_rows`: index, section_after (plus section_before), subtype, hit (1
  only for PAC, IAC, HC), defined (subtype not null), pitch_jump_semitones and harmonic_continuity from the seam values,
  and density_step_signed and density_step_abs from the SMF (onsets with duration > 0 per quarter note in the bar
  holding the boundary and the bar holding the tick before, under the SMF metre map), cross-checked against the
  reported density step (tolerance 1e-9).
- **FR-003**: The realisation checks MUST equal e17: assert_ok (seed S, humanize off, groove 0 and a scored-notes
  sha256), smf_notes_match (scored notes sha256 equals the realisation's), identity_same (per-track identity hashes of
  the scored and the default user realisation equal and non-empty), identity_check ("holds by construction" when the
  realisation is unhumanised and identical, else "computed").
- **FR-004**: The record MUST carry scope and default_scope (cadence scope of both realisations), sep1 (FR edge case),
  metrics (every non-seam registry metric with a numeric value, as `studio analyze --all` reports it), track_notes,
  transition_fallback (a TRANSITION engine fallback warning), overlap_rewrites and density_problems.
- **FR-005**: transition_counts MUST be null and, for boundary-aware records, mg766_differs null with the reason "no
  transition-off mode and no transition_counts on this build" (chore C14); for default records both are null. The
  result MUST carry an `mg766_check` block stating the check is not available and why.
- **FR-006**: `summary` MUST equal e17 `seed_values`: rate (hits / n), undefined (undefined / n), hits, undefined_n, n
  and the means of the defined secondaries (CPython 3.12 `sum` order).
- **FR-007**: The command MUST be registered for both studio hosts with the mg.studio.cli/1 envelope, exit codes (0, 1,
  2, 3, 5), a closed parameter schema (seeds and mode required), an output schema, side effect `read`, base revision
  `none` and a catalog example; the command catalog, action audit and studio client wrapper MUST be regenerated by
  their generators.
- **FR-008**: The result MUST be canonical JSON with no clock, host or directory (the plan as file name and sha256).
- **FR-009**: The command MUST be read-only and offline (writes no SMF).
- **FR-010**: The logic MUST live in the Qt-free core (src/analysis/seam_table.cpp); the command file realises the
  plan, parses options and maps errors, and names none of the frozen seam-contract entry points (the held-out guard of
  governance.r6_seam_contract_frozen stays unchanged).
- **FR-011**: Tests MUST use development plans (tests/fixtures/mgl/genres and an inline plan) only, never an R6-004
  plan, a registered input, out/r6-holdout or its backup.
- **FR-012**: Equivalence with e17 MUST be shown on development (D) inputs with a per-field comparison in the feature's
  equivalence log, sep1 reported as the one deliberate difference (C21).
- **FR-013**: Real-shaped inputs (equivalence-checklist condition 9): every field the record reads from studio output
  MUST be checked present in real `studio analyze --all` and `studio snapshot` output of a development plan.
- **FR-014**: scripts/experiments/e17 MUST stay unchanged in this feature.

### Key Entities

- **Record**: one (plan, seed, mode) realisation with its checks, rows, metrics and summary.
- **Boundary row**: one section boundary with cadence subtype, hit, defined and the secondaries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On 3 development plans x 2 seeds x 2 modes, 100% of the pinned record fields equal e17 (identical).
- **SC-002**: Every boundary-aware record has mg766_differs null with the C14 reason (pinned core test).
- **SC-003**: Two runs and both hosts give byte-identical results; the record's smf_sha256 equals the file `studio
  snapshot` writes for the same seed and mode.
- **SC-004**: Each refusal of User Story 2 gives its documented exit and error code.
- **SC-005**: `ctest -R "^(core\.r7_seam_table|cli\.r7_seam_table|core\.r7_seam_table_mg766_null)$"` passes.

## Assumptions

- "Dev plans" are tests/fixtures/mgl/genres plans (pop, rock, trap) at seeds 11 and 12, plus the inline core-test plan.
- No transition-off engine mode exists on this build (engine modes: default, boundary-aware), so the MG-766 check is
  not available; the command reports it, never computes a false.
- Predecessor MG-891 (the studio route) is passed.
