# Feature Specification: MGL validate and plan lint run the engine preconditions

**Feature Branch**: `feat/mg-1258-1280-plan`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1258. mgl validate and plan lint run engine preconditions (and patch-overlap checks), so ok:true implies compile succeeds. Source group PG-34 (product, MGL validation); source key G-12; nearest MG-831 (pass). Acceptance: AC-1: The X8 P019-style plan that validates today and fails at compile is refused by validate with the same code. [pass: P019-style dev plan / fail: validate ok:true] | AC-2: A valid plan stays ok:true and compiles. [pass: dev plan / fail: precondition false positive]. Offline only, mocks and dev fixtures, no provider contact."

**Background**: MG-831 made `midigenesis mgl validate`, the MCP tool `mgl.validate` (both MCP hosts) and the studio checks
give one verdict, but that verdict comes from the compile stages that run no engine. An engine checks its own inputs only
when it runs: for example the bass engines refuse a register narrower than one octave ("bass range must span at least an
octave"). One recorded Claude plan (cell P019 of the X8 benchmark, seed 2026) passed validation and then failed the strict
compile with `mgl.compile.engine_failed`. A patch that writes a note over a generated note of the same pitch
(`mgl.patch.overlap`) is likewise found only when the notes exist. After this feature a plan that validates also compiles.

## Clarifications

### Session 2026-12-12

Resolved by the lead agent under the autonomous-run rule (documented reversible defaults; no question was asked).

- Q: Should an engine refusal be an error or only a warning in validation, given that the default compile replaces a
  refusing engine by its role's fallback engine? → A: An error with the compile's code, judged against the strict
  compile (engine fallback off), because the acceptance asks for a refusal with the same code (FR-001, FR-002).
- Q: Which seed does the engine stage use? → A: The compile's default seed 1; engine preconditions in this build are
  input checks, not seed-dependent (Assumptions).
- Q: Does the MCP `mgl.lint` tool gain the engine stage, or only the CLI lint? → A: All three lint surfaces (FR-005).
- Q: Can the engine stage make validation slow or unbounded? → A: It runs once, only after every generator-free stage
  passed and the resource estimate is within the compile limits (FR-001, Edge Cases).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Validate refuses a plan whose engine will refuse it (Priority: P1)

An agent (a model in the validate-then-compile loop, Claude Code over MCP) or a person validates an MGL plan whose bass
track has a register narrower than one octave, then compiles it. Today validation says ok and the strict compile fails.
After this feature validation refuses the plan with the same diagnostic code the compile gives, at the same track, so the
agent can repair it before compiling.

**Why this priority**: an ok that the compile then contradicts wastes a model turn and was the one recorded engine failure
after validation (P019); it is AC-1.

**Independent Test**: `core.mgl_validate_engine_preconditions` builds a P019-style development plan (a bass track with
REGISTER C2..G2) and checks the shared validation, the CLI `mgl validate`, and the strict compile.

**Acceptance Scenarios**:

1. **Given** the P019-style plan (valid syntax, names and ranges; bass register 7 semitones wide), **When** it is
   validated through the shared validation used by `midigenesis mgl validate`, MCP `mgl.validate` and the studio checks,
   **Then** the verdict is not ok and an error diagnostic `mgl.compile.engine_failed` names the engine, the track and the
   section, with the engine's own reason ("bass range must span at least an octave").
2. **Given** the same plan, **When** it is compiled with the engine fallback off (the strict compile of the benchmark),
   **Then** the compile fails with the same code `mgl.compile.engine_failed`; validation and strict compile agree.
3. **Given** the same plan, **When** `midigenesis mgl validate PLAN` runs, **Then** it exits with the compile's exit
   class for that code (generation, 6), not 0, and `--json` prints `ok: false` with the diagnostic.
4. **Given** the same plan, **When** the plan lint runs (`midigenesis mgl validate --lint`, `studio plan lint`, MCP
   `mgl.lint`), **Then** the lint result is not ok and lists the `mgl.compile.engine_failed` finding.

---

### User Story 2 - A valid plan stays valid and compiles (Priority: P1)

A plan whose engines all accept their inputs validates exactly as before (ok, the same warnings) and compiles.

**Why this priority**: a precondition check that refuses good plans would block every agent loop; it is AC-2.

**Independent Test**: the same test validates the development plan with a one-octave-plus bass register and every guide
example, then compiles each with the engine fallback off.

**Acceptance Scenarios**:

1. **Given** the same plan with the bass register widened to C2..C3 (12 semitones), **When** it is validated, **Then**
   the verdict is ok with no error, and the strict compile succeeds.
2. **Given** every MGL guide example that validated before this feature, **When** it is validated after it, **Then** it
   is still ok and each compiles with the engine fallback off (no precondition false positive).

---

### User Story 3 - A patch that overlaps generated notes is found by validation (Priority: P2)

A plan whose PATCH writes a NOTE onto a generated note of the same pitch at the same time compiles to a refusal
(`mgl.patch.overlap`). Validation reports the same refusal.

**Why this priority**: named in the scope ("and patch-overlap checks"); rarer than engine preconditions.

**Independent Test**: the same test validates a plan whose patch overlaps a note the plan's own theme writes.

**Acceptance Scenarios**:

1. **Given** a plan with a THEME track that plays C4 on beat 1 and a PATCH that adds a C4 note at the same time and
   track, **When** it is validated, **Then** the verdict is not ok with the error `mgl.patch.overlap`, the code the compile
   gives.

### Edge Cases

- A plan that already fails a generator-free stage (syntax, names, ranges, arrangement): the engine stage does not run;
  the diagnostics are the ones of today (no second error for the same cause).
- A plan whose resource estimate is over the compile limits: the engine stage does not run (the existing
  `mgl.compile.too_large` style refusal stays the answer); validation never runs an unbounded compile.
- A plan validated over a base composition (`inspect --base`, the studio over an open song): the engine stage runs over
  that base, as the compile would.
- Warnings and notes of the engine stage (for example the fallback warning, which cannot occur with the fallback off)
  are not added: the engine stage adds error diagnostics only, so the warnings a valid plan shows are unchanged.
- An engine whose refusal could depend on the seed: today's engine preconditions are checks of register, role and
  parameter inputs and do not depend on the seed; the engine stage uses the compile's default seed (1) and the result
  says nothing about other seeds beyond that (recorded as an assumption).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shared plan validation (the one used by `midigenesis mgl validate`, MCP `mgl.validate` in both MCP
  hosts, `studio mgl validate`, `studio plan lint` and the LLM plan check of the AI song flow) MUST, after every
  generator-free stage passes and the resource estimate is within the compile limits, run the plan's engines and patches
  once, as the strict compile does (engine fallback off, compile seed 1, the base composition when one is given).
- **FR-002**: Every error that run produces MUST be reported as a validation error with the compile's own code,
  location, path, message and hint (`mgl.compile.engine_failed`, `mgl.patch.*` and any other compile error); validation
  is then not ok.
- **FR-003**: The engine stage MUST add no warning or note, so a plan that validated ok before this feature shows the
  same diagnostics after it unless an engine or patch refuses it.
- **FR-004**: `midigenesis mgl validate` MUST exit with the exit class of the reported code (generation, 6, for
  `mgl.compile.engine_failed`; validation, 5, for patch refusals) and `--json` MUST print `ok: false`.
- **FR-005**: The plan lint surfaces (`mgl validate --lint`, `studio plan lint`, MCP `mgl.lint`) MUST report the
  engine-stage errors as error findings (rule = the compile code) so their ok is false for such a plan.
- **FR-006**: The generator-free preview (`mgl inspect`, the dry run) MUST stay generator-free; only the validation
  pipeline gains the engine stage.
- **FR-007**: Offline only: no provider is contacted; tests use development plans written in the test only.

### Key Entities

- **Engine stage**: the run of the plan's engines and patches inside validation; its only output is the list of compile
  errors.
- **P019-style plan**: a development plan (not the recorded cell) with a bass track whose register is narrower than one
  octave.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the P019-style plan, validation reports `mgl.compile.engine_failed` and is not ok (0 plans of this kind
  validate ok).
- **SC-002**: For the widened plan and every guide example, validation is ok and the strict compile succeeds (0 false
  positives).
- **SC-003**: For the patch-overlap plan, validation and compile report the same code.
- **SC-004**: For every plan in the tests, "validation ok" implies "strict compile ok" (seed 1).

## Assumptions

- The compile's default seed (1) is the seed of the engine stage; engine preconditions in this build do not depend on the
  seed. A plan compiled later with another seed is covered as far as that holds.
- MG-831's parity between CLI and MCP continues to hold because both read the same shared validation.
- "Plan lint" means the three lint surfaces named in FR-005.
- Reversible lead default: engine-stage errors are added to validation, not turned into warnings, because the
  acceptance asks for a refusal with the compile's code.
