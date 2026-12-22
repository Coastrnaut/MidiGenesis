# Feature Specification: Base plan feasibility check before sealing (MG-1873)

**Feature Branch**: `feat/r7-g049-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1873 (source CAP-0349 part 2, actor researcher, artifact base plan feasibility check). Acceptance AC-2:
"One offline compile per base plan at the fixed check seed 0, never a brief seed. It checks only: the plan compiles;
scope tracks have notes in every scope bar; at least 8 scope notes; at least 16 locked notes; each by-construction
check fails. It returns codes only, never notes. Final inclusion still runs at the brief seed."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: Which bars are "scope bars"? → A: Bars from_bar through to_bar inclusive, counted from 1, as in the kit's scope object; a note belongs to the bar its start falls in.
- Q: How does an infeasible base show in the exit status? → A: The check always finishes with exit 0 and a result document whose `feasible` is false and whose `codes` list the failures; a malformed brief (no scoped object, unknown track, bad bars) is refused as today's kit codes are (exit 7) with no result.
- Q: What is the input file? → A: One brief JSON object that holds the `scoped` object (as in a brief set), or the bare scoped object itself.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A base plan that cannot carry a scoped brief is caught before sealing (Priority: P1)

A researcher prepares scoped briefs (a base song, its locked tracks and a scope of bars and tracks to change). A base
whose scope is empty in some bar, or that locks too few notes, makes the lock and scope measures meaningless. The
researcher runs one check per base before sealing the brief set and gets a list of codes.

**Why this priority**: an infeasible base wastes the run and its measures cannot fail, so they prove nothing.

**Independent Test**: run the check on a feasible base and on bases planted with each defect.

**Acceptance Scenarios**:

1. **Given** a base that compiles, with notes on every scope track in every scope bar, at least 8 scope notes and at
   least 16 locked notes, **When** checked, **Then** the result is feasible with no codes.
2. **Given** a base plan that does not compile, **When** checked, **Then** the only code is `compile_failed`.
3. **Given** a scope track with no note in one scope bar, **When** checked, **Then** the codes include
   `scope_bar_empty`.
4. **Given** fewer than 8 notes in scope, **When** checked, **Then** the codes include `scope_notes_below_minimum`.
5. **Given** fewer than 16 locked notes, **When** checked, **Then** the codes include `locked_notes_below_minimum`.
6. **Given** a base where a planted edit of one locked note is not caught by the lock check (no locked note), or a
   planted edit outside the scope is not caught by the scope check (nothing outside the scope), **When** checked,
   **Then** the codes include `lock_check_vacuous` or `scope_check_vacuous`.
7. **Given** any base, **When** checked, **Then** the result names no note, pitch, bar content or MGL text, only codes
   and counts' pass or fail.

### Edge Cases

- The brief's own seed is ignored by the check; the compile always uses seed 0, and the result records seed 0.
- A lock track or scope track not in the base, or a scope with from_bar after to_bar or bars beyond the song, is refused
  as `evidence.kit.scope_invalid` (exit 7), no other checks run.
- A brief without a scoped object or base plan is refused as `evidence.kit.base_plan_missing` (exit 7).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST compile the base plan once, offline, at seed 0, whatever seed the brief carries.
- **FR-002**: It MUST check exactly: the plan compiles; every scope track has at least one note starting in every scope
  bar; at least 8 notes of scope tracks start in the scope bars; at least 16 notes are locked (notes of lock tracks);
  a planted edit of one locked note is detected by the lock comparison; a planted edit of one note outside the scope is
  detected by the out-of-scope comparison.
- **FR-003**: The result MUST hold only the schema, the seed (0), feasible (true/false) and the list of codes, in the
  order of FR-002; never a note, a pitch, a track's content or plan text.
- **FR-004**: When the plan does not compile, the result MUST be `compile_failed` only.
- **FR-005**: It MUST send nothing, write nothing and read only the brief file.
- **FR-006**: Final inclusion still compiles at the brief seed (the kit's run path is unchanged).
- **FR-007**: Test `evidence.kit_base_check` MUST cover the feasible base and one planted base per code.

### Key Entities

- **Scoped brief**: the kit's scoped object (base_plan, lock_tracks, scope {from_bar, to_bar, tracks}).
- **Check result**: schema `mg.kit.base_check/1`, seed 0, feasible, codes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 planted defects (one per code) are reported with their code; the feasible base reports none.
- **SC-002**: 0 notes or plan text in any result.
- **SC-003**: The same brief with two different brief seeds gives byte-identical results.

## Assumptions

- The check is a command of the evidence tool's kit, beside the scoped operations it serves (MG-1109); the ledger's
  "(studio mgl)" names the MGL plan path it uses, not a studio verb. Offline, 0 USD.
