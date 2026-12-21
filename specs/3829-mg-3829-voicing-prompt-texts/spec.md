# Feature Specification: The texts for the AI say that VOICING changes the chords (MG-3829)

**Feature Branch**: `feat/g-mgl-anchors`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3829: "New versions of the prompt texts that still say VOICING changes nothing". Predecessor MG-1518 made VOICING
heard and listed the texts and their new wording (its `contracts/ai-texts.md`).

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Do existing plan prompt versions change? → A: Their registered texts do not. The MGL reference that every version embeds is a living text with a hash of its own (rule of MG-651); its VOICING sentence is corrected, so every version now reads the right rule there.
- Q: Which plan prompt version does the app send without a choice? → A: Still version 2, as before. The rule of MG-628 and MG-3793 stands: another default is the owner's choice. The corrected counterparts are chosen by number.
- Q: Which wording? → A: The one that MG-1518 fixed: the lists of statements without effect lose the word VOICING, and the reference says what it does. No other word of the texts changes.
- Q: Which version of a part's rules do role comments use? → A: The newest, as before; the form part's rules get a version 2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The AI may use VOICING (Priority: P1)

A musician lets an AI write the plan. The AI reads that VOICING shapes the chords, so it can use it when the brief asks for open or
close chords.

**Why this priority**: today the texts tell the AI not to rely on a statement that works.

**Independent Test**: read every text of the new versions and look for a sentence that calls VOICING without effect.

**Acceptance Scenarios**:

1. **Given** a corrected plan prompt version, **When** its complete text is put together, **Then** no sentence in it says that VOICING changes nothing, is only recorded or must not be relied on, and the text says that VOICING shapes the chords.
2. **Given** the old sentence is put back into one of the new texts, **When** the check runs, **Then** it fails and names the text.

### User Story 2 - Old requests stay explainable (Priority: P1)

Somebody looks up what was sent for an old song.

**Independent Test**: compare the hash of every registered older text with its record.

**Acceptance Scenarios**:

1. **Given** the registered texts of before, **When** they are read by number, **Then** each has the hash it had.
2. **Given** no choice of a version, **When** a plan is asked for, **Then** version 2 is sent as before.

### Edge Cases

- An unknown version number is refused where it was refused before, and otherwise means version 2.
- VOICING on parts that play no chords still warns; the texts do not promise more than MG-1518 built.
- The complete text of a version stays inside the size limit of plan prompts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each registered text that says VOICING has no effect MUST get a new version without that statement: the plan rules (kit, and kit with guide), the songwriter guide, the songwriting rules and the rules of the form part.
- **FR-002**: The MGL reference for models MUST say that VOICING shapes the chords of engine tracks.
- **FR-003**: Every registered older text MUST keep its hash.
- **FR-004**: Plan prompt versions 5, 6 and 7 MUST be versions 2, 3 and 4 with the corrected texts and MUST be selectable wherever a version can be chosen. The default MUST stay 2.
- **FR-005**: A new text MUST differ from its older version only in the statement about VOICING.
- **FR-006**: The composed text of the largest version MUST stay within the existing limit of 13,600 bytes.
- **FR-007**: No request to a provider is made for this feature.

### Key Entities

- **Registered text**: id, version, text, hash; never changed once released.
- **Plan prompt version**: a number that names a set of registered texts plus the MGL reference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 sentences in the texts of versions 5, 6 and 7 and in the newest version of every registered text say that VOICING changes nothing.
- **SC-002**: 100% of the hashes registered before are unchanged.
- **SC-003**: Test `core.prompt_voicing_text` passes, and fails when the old sentence is put back in any new version.

## Assumptions

- MG-1518 is merged: VOICING shapes the chords of engine tracks that play chords.
- The other words in those lists (FOLLOW, VARIATION, DEVELOPMENT, ENERGY ... TO) are outside this feature.
