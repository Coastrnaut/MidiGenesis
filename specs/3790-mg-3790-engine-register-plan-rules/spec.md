# Feature Specification: A register is checked before the song is compiled, and a plan is written from a checked song spec

**Feature Branch**: `feat/g-engines-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3790 (from MG-2605 AC-4 and AC-5). AC-1: the validator rejects or explains an incompatible register before compile, and late
recovery is distinct. AC-2: split into K3 spec and K4 plan, with the 7 plan rules and the engine limits (docs/lab/songwriter-guide.md:165).

## What exists

- `mgl lint` tries each engine in its track's register and names a refusal with the smallest register that works (MG-619, MG-3793).
- `mgl validate` refuses a plan that an engine would refuse (MG-1258), but its advice is only "check the engine parameters and register".
- `mgl compile` replaces an engine that refuses by another one and warns (MG-636, MG-2605).
- The plan prompt has the kit's plan rules (MG-625) and, in one version, all measured engine limits (MG-3793). There is no song spec step: the
  model chooses form, harmony, registers and engines while it writes the plan, and nothing compares the plan with what was agreed.

## Clarifications

### Session 2026-12-21 (autonomous defaults, reversible)

- Q: Does compiling now refuse a register that does not fit? → A: No. The replacement by another engine stays, with its warning; only validation refuses.
- Q: Is the spec step added to the studio's plan request? → A: No. It would double the paid requests of each song; it is offered as prompts and checks on the command line first.
- Q: Which engines may a spec use? → A: Any engine of the catalogue that is not on the avoid list and accepts the role; there is no shortlist per genre in the product.
- Q: Which statements does rule 6 forbid? → A: FOLLOW, VARIATION, DEVELOPMENT and ENERGY ... TO, as the plan prompt of today. The text says that contrast comes from rule 5, not that the statements do nothing.
- Q: How exact must a register be? → A: The plan's register is the one of the spec, to the semitone.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know before compiling that a register does not fit (Priority: P1)

A musician writes a bass engine into a register of 5 semitones. Validating the plan refuses it and says how wide the register must be. The
message is another one than the warning of a compile that replaced the engine.

**Why this priority**: 6 of 8 plans of an earlier trial failed only on this.

**Independent Test**: validate a plan with a too narrow register, then compile it, and compare the two messages.

**Acceptance Scenarios**:

1. **Given** a plan whose engine refuses its register, **When** it is validated, **Then** it is refused, and the message names track, section, engine, the width of the register and the smallest width and section length that the engine needs.
2. **Given** the same plan, **When** it is compiled, **Then** the song is made with another engine, with the existing warning that has its own code.
3. **Given** a plan whose engines accept their registers, **When** it is validated, **Then** nothing changes.

---

### User Story 2 - Agree on a song spec, then write the plan (Priority: P1)

A musician or an AI first writes a short song spec: form, harmony loops, parts with engine and register. It is checked without any model.
Only then the plan is written from it, with the 7 plan rules and the limits of exactly the engines that the spec uses. The plan is checked
against the spec.

**Independent Test**: check a good spec and planted wrong ones; build the two prompts; check a good plan and one planted plan for each rule.

**Acceptance Scenarios**:

1. **Given** a song spec, **When** it is checked, **Then** every problem is named with its place, what was found and what is required: section lengths, loops that do not divide them, unknown or avoided engines, registers outside the role's range or narrower than the engine needs, a chorus with no more energy than the verses.
2. **Given** a checked spec, **When** the plan prompt is made, **Then** it holds the 7 plan rules, the spec and the limits of the spec's engines, and no other engine's.
3. **Given** a plan that breaks one of the 7 rules, **When** it is checked against the spec, **Then** the finding names that rule.
4. **Given** a plan as the spec asks, **When** it is checked, **Then** there is no finding.

### Edge Cases

- A spec that is no JSON object, has unknown fields, or has the wrong types: refused with the place.
- A spec with links, file paths or code in its texts: refused, as such texts are for provider prompts.
- An engine that cannot be measured on the test input: its limits are said to be unknown, never guessed.
- A register that is wide enough on the test input but refused with this harmony: the plan check finds it, because the plan's own engine stage runs.
- A plan with sections renamed or in another order: each difference is named once.
- A part of the spec that the plan leaves out, or a track that the spec does not have.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When an engine refuses its input during validation, the finding MUST give the engine's measured limits (bars and semitones) beside the section's bars and the register's width. The code of the finding stays.
- **FR-002**: The refusal of validation and the replacement during compile MUST keep different codes and severities (error, warning).
- **FR-003**: The product MUST hold two versioned prompts: one that asks for a song spec, and one that asks for a plan from an approved spec; each with its repair turn. The prompts in use today and their versions stay as they are.
- **FR-004**: The plan prompt MUST state the 7 plan rules: follow the spec exactly; one 4-bar harmony per section type; role and register for each track, with the spec's engines only; melody tracks as the spec says; contrast by section overrides with the drums muted in the intro; none of the statements that the kit forbids; no links, paths, code or copied music.
- **FR-005**: The plan prompt MUST list, for each engine of the spec and for no other, the smallest section length and register width, or "not measured".
- **FR-006**: A song spec MUST be checked without a model, with a finding (rule, place, found, required) for each problem.
- **FR-007**: A plan MUST be checked against its spec without a model, with one finding rule for each of the 7 plan rules.
- **FR-008**: The checks and prompts MUST be usable from the command line, offline, without sending anything.
- **FR-009**: Asking a model for the spec and the plan inside a song session is not part of this feature; the plan request of the studio stays byte-identical.

### Key Entities

- **Song spec**: title, preset, mood, tempo, key, meter, form (sections), harmony (one loop per section type), hook in words, parts (name, role, engine or theme, register, program).
- **Finding**: rule, place, what was found, what is required.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a too narrow register, validation names the needed width; with that width the plan is accepted.
- **SC-002**: Each of the 7 rules is refused by its own rule name on one planted plan; the good plan has 0 findings.
- **SC-003**: The good spec has 0 findings; each planted wrong spec has a finding of the expected rule.
- **SC-004**: Without the limits (the state after MG-636) the check of a narrow register fails to find it; the test shows this.
- **SC-005**: All stored prompts and the studio's plan request keep their bytes.

## Assumptions

- The spec format is the one of the research kit (`mg.lab.song_spec/1`), with the product name `mg.song_spec/1` and without the album part, which the album feature owns.
- The rule on melodies follows the product of today: a lead plays the engine or the theme that the spec names, because the separate hook step does not exist in the product.
- Whether a plan from a spec is better than a one-shot plan is not claimed; it needs paid runs.
