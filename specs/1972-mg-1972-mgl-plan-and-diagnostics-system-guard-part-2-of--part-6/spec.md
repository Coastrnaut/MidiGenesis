# Feature Specification: register warning before compile (MG-1972)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1972, AC-7: "Before compile, a warning names the required range and a fitting strategy when a track's
register cannot host its engine. Test mgl.register_warning [fail: The compile silently clamps notes.]"

## Context

Today the check exists only inside the opt-in plan lint (`mgl validate --lint`, rule `lint.register.engine_minimum`). Its
hint names the wider span but only says "or choose an engine that works in a narrower band"; it does not name an engine.
A plain validation (`mgl validate`, the editor's plan check, the workspace commit preview) says nothing, so the person
learns of the problem only at compile.

## Clarifications

### Session 2026-12-22

- Q: Why is the warning a warning in validation while the lint reports an error? → A: Validation must not refuse plans
  that were valid (old files load unchanged); the lint is opt-in and keeps its error. Both name the same engine.
- Q: How much may the warning slow validation? → A: The engine probe runs once per (engine, role, register) per
  validation and is cached; a plan of 8 tracks validates at most 1 second slower on the record machine, measured in the
  test on the planted plan.
- Q: Does the workspace refuse to commit such a plan? → A: No; the warning shows in the commit preview and the commit goes
  ahead, as with other warnings.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Warned at validation with the range and an engine that fits (Priority: P1)

A person writes a track whose REGISTER is narrower than its engine accepts. Validation warns before compile, names the
range the engine needs and names a built-in engine of the same role that works in the written register.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: `mgl.register_warning`.

**Acceptance Scenarios**:

1. **Given** a lead track with an engine whose measured minimum span is above the written REGISTER span, **When** the plan is
   validated, **Then** one warning `mgl.sem.register_engine_fit` ("register cannot host engine") names the track, the engine,
   the written range, the range it needs (for example "needs at least 12 semitones, e.g. C4..C5") and one fitting engine
   ("or use <engine>, which works in C4..E4"), and the plan stays valid.
2. **Given** the same plan, **When** it is compiled, **Then** the compile either announces the replacement
   (`mgl.compile.engine_fallback`) or refuses the cell with the engine's own code; it never writes the requested engine's
   notes squeezed into the narrow register without a message.
3. **Given** a register that every built-in engine of that role refuses, **When** validated, **Then** the warning says
   "no built-in engine of role <role> works in <range>" and still names the needed range.
4. **Given** a plan whose registers all fit, **When** validated, **Then** no new warning appears and the diagnostics equal
   today's.

### User Story 2 - Lint and validation agree (Priority: P2)

**Why this priority**: two different hints for the same track would confuse the person.

**Independent Test**: `mgl.register_warning` (lint case).

**Acceptance Scenarios**:

1. **Given** the plan of story 1, **When** it is linted, **Then** `lint.register.engine_minimum` keeps its code and
   severity, and its hint names the same fitting engine as the validation warning.

### Edge Cases

- Drum tracks and tracks without an engine are skipped (as the lint does today).
- A track with no REGISTER: no new warning (the lint's `lint.register.missing` covers it); the engine runs in the
  instrument's range.
- Unknown engine: the existing validation error stands; no fit warning.
- Several engines on one track (section overrides): one warning per refusing (track, engine) pair, in plan order.
- Two engines fit: the one named is chosen deterministically (see FR-003).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Plan validation (the shared plan check used by `mgl validate`, the editor and the workspace commit preview)
  MUST report warning `mgl.sem.register_engine_fit`, name "register cannot host engine", for each pitched (track, engine)
  pair whose engine refuses the written REGISTER.
- **FR-002**: The warning MUST name the track, engine, written range and span, the needed span with an example range
  starting at the written low note, and one fitting engine with its range, or say that none fits.
- **FR-003**: The fitting engine MUST be the first engine of the track's role in the documented fallback chain, then in
  catalogue order, that accepts the written register; the choice is the same on every run.
- **FR-004**: The warning MUST NOT refuse a plan, change compile output or song hashes, or change any old plan's
  validation result; old `.mgl` files load unchanged (no grammar change, no version bump).
- **FR-005**: The lint rule `lint.register.engine_minimum` MUST keep its code and severity and use the same fitting-engine
  text.
- **FR-006**: Compile of such a plan MUST announce any replacement or refuse; the test proves no unannounced squeezed output.
- **FR-008**: The probe MUST be cached per (engine, role, register) within one validation, so the added time on an 8-track plan stays under 1 second.
- **FR-007**: The new code MUST be registered in the diagnostic registry with its name and severity.

### Key Entities

- **Register fit finding**: track, engine, written low/high, needed span, fitting engine (or none).

## Success Criteria *(mandatory)*

- **SC-001**: On the planted narrow-register plan, validation gives exactly one `mgl.sem.register_engine_fit` warning with
  the needed range and a named engine that accepts the register.
- **SC-002**: On the version corpus and the MGL fixtures, validation outcomes (valid or not) and compile hashes are
  unchanged.
- **SC-003**: The planted fault "compile clamps notes into the register without a message" fails `mgl.register_warning`.
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

## Assumptions

- The engine's acceptance of a register is measured with the existing engine probe that the lint uses (offline,
  deterministic, catalogue fixture).
- Validation already reads the engine catalogue; the probe is cached per (engine, role, register).

## Notes

- Estimated about 2.5 h; no split proposed.
- No metric registry row and no change to what the CHART reads.
