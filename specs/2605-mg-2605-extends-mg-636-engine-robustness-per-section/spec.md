# Feature Specification: Fallback records keep the refusal stage and code apart from the compiler's own code

**Feature Branch**: `feat/g-engines-2` (spec folder `specs/2605-mg-2605-extends-mg-636-engine-robustness-per-section`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2605 AC-1 (after the lead split of 2026-12-20; AC-2..AC-6 moved to MG-3789/3790/3791; source R8-332,
extends MG-636): "Record validation and compiler codes separately; a fallback success masks the original engine
precondition. (residual after MG-636)". The second clause names today's fault; this feature removes it.

**Background**: MG-636 lets a song compile when one engine refuses one section: the role's fallback engine writes the
section and the compiler announces it with its own warning code. The record of that fallback keeps a single refusal
code, with no word on whether the request was refused by the input checks before the engine ran (an unknown engine, a
parameter out of range, an unknown parameter, a bad register) or by the engine's own precondition (too few bars, too
narrow a register). Once a fallback succeeds, the section sounds normal and the only trace of why is folded into the
announcement's text.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Should a validation-stage refusal still be replaced by the fallback engine, or should it stop the compile? → A: It is still replaced (MG-636 behaviour unchanged); the record now says it was an input-check refusal, so a tool can act on it. Changing the behaviour would be a new id.
- Q: Should the stage appear in the announcement text or the studio JSON now? → A: No; text and JSON stay byte-identical, the stage lives on the records (fallback record and compile fallback row).
- Q: Do the failed fallback attempts also get a stage? → A: No; attempts keep today's "engine: [code] message" strings; only the requested engine's refusal is staged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tell an input mistake from an engine limit after a fallback (Priority: P1)

A musician, an AI agent or a census tool reads a compile whose section was written by a fallback engine. It can see,
as separate recorded facts, (a) the compiler's announcement code, (b) the original refusal code and message, and (c)
whether that refusal came from the input checks ("validation") or from the engine's own precondition ("engine"), so
it can fix the plan (a validation mistake) or choose another engine (an engine limit).

**Why this priority**: it is the whole criterion.

**Independent Test**: run a section through the fallback with planted refusals of each stage and compile a plan whose
lead engine refuses a short section; read the records.

**Acceptance Scenarios**:

1. **Given** an engine whose own precondition refuses the section (a two-bar-minimum engine on one bar), **When** the
   fallback writes the section, **Then** the record keeps the engine's code and message, its stage is "engine", and
   the writing engine is named.
2. **Given** a request refused by the input checks (a parameter out of its range; an unknown engine), **When** the
   fallback writes the section, **Then** the record keeps the input-check code, and its stage is "validation".
3. **Given** a compiled plan whose lead engine refuses its short intro, **When** the compile finishes, **Then** the
   announcement carries the compiler's own code, the fallback row carries the engine's refusal code and the stage
   "engine", and the two codes differ.
4. **Given** a section the requested engine writes, **When** it runs, **Then** no fallback record exists.
5. **Given** no fallback engine can write the section, **When** it is left silent, **Then** the record still keeps the
   original code and stage.

### Edge Cases

- A refusal code outside both families (a future engine code) is an engine-stage refusal.
- Strict compiles (fallback off) keep today's error unchanged.
- Announcement wording, the song report's notes and the studio's JSON stay byte-identical (no golden churn).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every fallback record MUST carry a stage: "validation" when the refusal code is an input-check code of
  the engine registry (codes beginning `registry.`: unknown, disabled, unknown parameter, parameter out of range, bad
  input), else "engine" (any other code, an empty one included).
- **FR-002**: A fallback record MUST keep the original refusal code and message whether the fallback wrote the section
  or not (a fallback success never replaces or hides them).
- **FR-003**: The compiler's per-cell fallback row MUST carry the refusal code and the stage, separate from the
  announcement's own code `mgl.compile.engine_fallback`.
- **FR-004**: The stage MUST be derived from the code by one shared rule, used by the compiler and the song engine.
- **FR-005**: Announcement text, song report notes, studio JSON and every compiled note MUST stay unchanged.
- **FR-006**: A Qt-free check registered as `backlog.r8_332.ac01_validation_and_compiler_codes_separate` MUST cover
  scenarios 1-5 and fail if a fallback success drops the original code or the stage.
- **FR-007**: The core stays Qt-free; no CHART metric changes.

### Key Entities

- **Fallback record**: requested engine, writing engine (or none), refusal code, refusal message, refusal stage,
  failed attempts.
- **Fallback row** (compile): track, section, requested engine, writing engine, refusal code, refusal stage, family pick.
- **Refusal stage**: "validation" or "engine".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted fallbacks keep their original code, with the expected stage, in both the success and the
  silent case.
- **SC-002**: In the compiled plan the announcement code and the recorded refusal code differ and both are present.
- **SC-003**: The existing MG-636 robustness check and the engine-limits catalogue check pass unchanged.

## Assumptions

- "Validation codes" are the registry's input checks; "compiler codes" are the compiler's own diagnostic codes.
- The studio JSON gains no field now (its schema is shared with the evidence census); a later id may surface the stage.

## Dependencies

- MG-636 (pass): per-section fallback, announcement, fallback chain.
- Chore C19: the compiler's per-cell fallback rows.
