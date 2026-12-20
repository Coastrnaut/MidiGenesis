# Feature Specification: Prompt kit lessons for register and texture (MG-1975)

**Feature Branch**: `feat/g012-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "Prompt kit lessons: register and texture lessons. AC-4: Add the listed songs2 lessons (register floor and width per engine family, stacking bands, extended chord symbols, steps mixed with chord-tone skips, contour gestures in chant hooks) as advisory hints citing their source. The test lists each one. No claim that they improve songs." Source CAP-0412 (part 3), actor system, artifact MGL plan and diagnostics.

## Clarifications

### Session 2026-12-19

- Q: Where is the opt-in set? → A: A boolean `lessons` in the plan prompt options (default false); nothing else (CLI, studio) turns it on in this id.
- Q: Where does the block go in the request? → A: Appended to the end of the system instructions after a blank line, so the rest of the instructions keep their bytes.
- Q: Does turning lessons on change the request's prompt version? → A: No; the request records `plan.lessons` v1 in its prompt identity text only through the block itself, and the planner version stays the same.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The planning model can be shown the songs2 lessons as advice (Priority: P1)

A person or an experiment running the AI planner turns on the lessons. The model's plan instructions then carry five short advisory hints learned while writing the songs2 MGL set: keep each part above its register floor and give each engine family the width it needs; stack parts in separate bands; use extended chord symbols as a chord-tone budget; mix steps with chord-tone skips; give chant hooks a contour gesture. Each hint names where it came from and says plainly that it is advice, not a rule, and that it has not been shown to improve songs. When the lessons are off (the default), nothing the model is sent changes.

**Why this priority**: It is the whole capability.

**Independent Test**: `ai.prompt_kit_lessons` lists the five lessons with their source, renders them into the plan instructions only when opted in, and checks that the default request is unchanged.

**Acceptance Scenarios**:

1. **Given** the lessons are on, **When** a plan request is built, **Then** its instructions end with a lessons block listing the five lessons, each with its source, and stating that they are advisory and not shown to improve songs.
2. **Given** the lessons are off (default), **When** a plan request is built, **Then** the request is byte-for-byte the same as before this feature.
3. **Given** the lesson list, **When** the test reads it, **Then** it holds exactly the five lessons named in AC-4, in that order, each citing `4dfaf356b:docs/lab/songs2/NOTES.md`.

### Edge Cases

- Lessons on with the historical v1 prompt (MG-593): the v1 prompt stays frozen; the lessons block is added only for the kit prompts (v2, v3), and v1 requests are unchanged.
- Lessons on in the repair turn: the repair turn keeps its own text; the lessons are part of the system instructions already sent, so nothing is repeated.
- No lesson is checked against the plan: the lessons add no finding, refusal or score.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST hold a fixed list of five lessons, each with an id, a one-paragraph advisory text and its source (`4dfaf356b:docs/lab/songs2/NOTES.md`, section "Lessons for teaching an AI"): `register_floor_width`, `stacking_bands`, `extended_chords`, `steps_and_skips`, `chant_contour`.
- **FR-002**: The lessons MUST be rendered into the plan instructions as one block, a new pinned prompt text `plan.lessons` v1, only when the planner's prompt options opt in.
- **FR-003**: The block MUST say that the lessons are advisory, come from offline symbolic notes (nobody listened), and are not shown to improve songs.
- **FR-004**: With the option off, and for the v1 prompt, every request MUST stay byte-for-byte unchanged.
- **FR-005**: The lessons MUST NOT add any check, finding, refusal or score.

### Key Entities

- **Lesson**: id, text, source.
- **Lessons option**: on or off (default off) in the plan prompt options.

## Success Criteria *(mandatory)*

- **SC-001**: The test lists all five lessons, each with its source, and finds each in the rendered block.
- **SC-002**: Default requests are unchanged (digest equality with the option off).
- **SC-003**: No product text or record claims the lessons improve songs.

## Assumptions

- The lessons' wording is a summary in this repository's own words of the source section; register numbers (bass at or above E1; 24 semitones for gv_/at_/comp_ families; 15 for bi_ families) are taken from that section and the engines' own minimum registers.
- MG-1973 (transition placement in prompt lessons, merged) keeps its own text; this id adds the five register and texture lessons only.
- Measuring any effect of the lessons is research's work and is out of scope.
