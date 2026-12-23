# Feature Specification: The texts for the AI say which directions change the notes (MG-3950)

**Feature Branch**: `feat/mg-3948-3953-prompt-words`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3950: "New plan prompt versions that no longer say FOLLOW, VARIATION, DEVELOPMENT and ENERGY ... TO have no
effect". Predecessors MG-637 (these statements change the notes) and MG-3829 (the same correction for VOICING).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default.

- Q: Does a corrected version keep an advice for uses without effect? → A: Yes, but not under `plan.kit.unrealised`: the plan report already warns `lint.directive.no_effect` for exactly those uses, so the kit rules stay silent for versions 8 to 10.
- Q: Which rules apply to a plan that a person repairs by hand? → A: The ones of today. No text was sent for that edit, and the stored attempt does not say which version it came from.
- Q: Which version do role comments use? → A (lead decision 2026-12-23, confirmed by research; it replaces "the newest rules of a part"): the texts main sent before this feature, form version 2 and melody version 1, byte for byte. Form version 3 and melody version 2 are registered but no role comment sends them before the owner's yes, which is asked for after MG-4444.
- Q: Does the plan from a song spec switch to the corrected text by itself? → A: No. Version 1 stays the one given without a choice; version 2 is chosen by number.
- Q: May a plan from a song spec use ENERGY a TO b when the spec states one energy? → A: Yes with version 2, when the start value is the energy of the spec.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The AI may use the directions that work (Priority: P1)

A musician lets an AI write the plan. Four directions of the plan language change the song: FOLLOW HARMONY fits a written theme to the
chords, VARIATION moves notes of an engine part, DEVELOPMENT changes the repeats of a theme, and ENERGY a TO b lets a section grow or
fade. Today the texts tell the AI that all four are only recorded. With a corrected version the AI reads what each one does, and reads
which uses have no effect.

**Why this priority**: the texts forbid the tools for growth and variety that the brief asks for.

**Independent Test**: read every text of the new versions and look for a sentence that calls one of the four without effect.

**Acceptance Scenarios**:

1. **Given** a corrected plan prompt version, **When** its complete text is put together, **Then** no sentence says that FOLLOW HARMONY, VARIATION, DEVELOPMENT or ENERGY ... TO is only recorded, is not realised or must not be relied on, and the text says what each of the four does.
2. **Given** the same text, **When** it is read for the uses without effect, **Then** it names FOLLOW TRACK and FOLLOW HARMONY on a track that plays an engine.
3. **Given** the text of version 2 in place of a corrected one, **When** the check runs, **Then** it fails and names the text.

### User Story 2 - The texts and the music cannot drift apart (Priority: P1)

Somebody changes how a plan becomes notes. If one of the four directions stops working, the check of the texts fails.

**Why this priority**: the wrong sentences came from such a change that nobody tied to the texts.

**Independent Test**: build the same small plan with and without each direction and compare the notes and their loudness.

**Acceptance Scenarios**:

1. **Given** a small plan, **When** it is built with and without each of the four directions, **Then** the notes or their loudness differ, for each direction.
2. **Given** a build that ignores VARIATION, **When** the check runs, **Then** it fails and names VARIATION.

### User Story 3 - The check of a plan agrees with the text that was sent (Priority: P1)

The AI gets a corrected text, uses ENERGY 0.4 TO 0.8, and the check of its plan does not advise against it.

**Independent Test**: check one plan with all four directions as an answer to the old and to a corrected version.

**Acceptance Scenarios**:

1. **Given** an answer to a corrected version with VARIATION, FOLLOW HARMONY on a theme and ENERGY ... TO, **When** it is checked, **Then** no finding `plan.kit.unrealised` is given.
2. **Given** the same answer to version 2, **When** it is checked, **Then** the findings are the ones of today, word for word.
3. **Given** an answer to a corrected version with FOLLOW TRACK, **When** it is checked, **Then** a warning `lint.directive.no_effect` names the track, and no finding `plan.kit.unrealised` is given.
4. **Given** a plan made from an approved song spec with the corrected text, **When** it is checked against the spec, **Then** the four directions are no finding; with the older text they are, as today.

### User Story 4 - Old requests stay explainable (Priority: P1)

Somebody looks up or replays what was sent for an old song.

**Independent Test**: compare the hash of every registered older text with its record.

**Acceptance Scenarios**:

1. **Given** the registered texts of before, **When** they are read by number, **Then** each has the hash it had.
2. **Given** no choice of a version, **When** a plan is asked for, **Then** version 2 is sent as before.
3. **Given** the text of version 2 with one word changed, **When** the check runs, **Then** it fails and names the text.

### Edge Cases

- An unknown version number is refused where it was refused before, and otherwise means version 2.
- The sentence "a theme does not follow the chords" is true only without FOLLOW HARMONY; the corrected texts say so.
- The complete text of a corrected version stays inside the size limit of plan prompts.
- A plan that a person repairs by hand is checked as today: that edit answers no request.
- DEVELOPMENT was never a finding of the kit rules and stays none.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each registered text that calls one of the four directions without effect or forbids it for that reason MUST get a new version without that statement: the plan rules (kit, and kit with guide), the songwriter guide, the songwriting rules, the rules of the form part and the rules for a plan from a song spec. The rules of the melody part get one for FR-003.
- **FR-002**: Every corrected plan prompt MUST say in its own rules what each of the four directions does, and that FOLLOW TRACK and FOLLOW HARMONY on an engine track change nothing.
- **FR-003**: A corrected text that says a theme does not follow the chords MUST add "unless its track says FOLLOW HARMONY".
- **FR-004**: Each corrected text MUST differ from the version it corrects only in the statements named in FR-001 to FR-003.
- **FR-005**: Every registered older text MUST keep its hash.
- **FR-006**: Plan prompt versions 8, 9 and 10 MUST be versions 5, 6 and 7 with the corrected texts and MUST be selectable wherever a version can be chosen. The default MUST stay 2.
- **FR-007**: The text for a plan from a song spec MUST be selectable by its version; without a choice version 1 is given as today.
- **FR-008**: The check of an answer MUST follow the prompt version of the request: for versions 1 to 7 every finding is as today; for versions 8 to 10 the kit rules give no finding for VARIATION, FOLLOW and ENERGY ... TO; uses without effect are named by the warning `lint.directive.no_effect`.
- **FR-009**: The check of a plan against a song spec MUST follow the version of its text: with version 2 only FOLLOW TRACK and FOLLOW HARMONY on an engine track are findings, and an ENERGY a TO b starts at the energy of the spec.
- **FR-010**: A test MUST show, for each of the four directions, that a plan with it gives other notes or another loudness than the plan without it.
- **FR-011**: The complete text of the largest version MUST stay within the existing limit of 13,600 bytes.
- **FR-012**: No request to a provider is made for this feature, and no version is called better than another.

### Key Entities

- **Registered text**: id, version, text, hash; never changed once released.
- **Plan prompt version**: a number that names a set of registered texts plus the plan language reference.
- **Direction**: one of FOLLOW HARMONY, VARIATION, DEVELOPMENT, ENERGY a TO b.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 sentences in the texts of versions 8, 9 and 10 and in the newest version of every registered text call one of the four directions without effect.
- **SC-002**: 4 of 4 directions change the notes or the loudness of their test plan.
- **SC-003**: 100% of the hashes registered before are unchanged, and the default version is 2.
- **SC-004**: For one plan with VARIATION, FOLLOW HARMONY and ENERGY ... TO the check gives 0 findings `plan.kit.unrealised` for versions 8 to 10 and the same findings as today for versions 1 to 7.
- **SC-005**: Each of the four planted faults (version 2 text, VARIATION ignored, version 2 edited, finding left on) makes its check fail.

## Assumptions

- MG-637, MG-620 and MG-3829 are on main: the four directions act, and VOICING is already corrected in versions 5 to 7.
- The plan language reference that every version embeds already describes the four directions correctly and does not change.
- Which version is the default is decided after a measured comparison, outside this feature.
