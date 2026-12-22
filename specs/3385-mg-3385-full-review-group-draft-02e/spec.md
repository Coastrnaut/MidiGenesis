# Feature Specification: Explicit metre or length overrides a preset default (MG-3385, DRAFT-02e)

**Feature Branch**: `feat/r7-g096-studio-cli`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-02e (pg CX007-0138, CX007-0142, CX007-0256, CX015-0455, CX016-0178): source labels (explicit / inherited / default) per control, length from prose, take comparison columns. Source: docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md at c16e2d982b.

## Clarifications

### Session 2026-12-22

- Q: When the preset is chosen by hand and the brief states no metre, what is the metre's source? → A: Inherited (from the preset); only a value stated in the brief or by an option is requested (recommended default).
- Q: How is a stated length kept when the preset is chosen by hand? → A: As the bar count the brief's plan made for it (whole bars at the plan tempo), so the preset's form is stretched to that length, as --bars does (recommended default).
- Q: How does the sources line name a value set by an option? → A: With the option: `requested meter 3/4 (--meter)`; values from the brief need no suffix (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An explicit metre wins and is labelled explicit (Priority: P1)

A musician asks for "waltz in 4/4". The plan's metre is 4/4 and its source reads explicit, also when the waltz preset is chosen by hand.

**Why this priority**: AC-1 of the draft; a stated value replaced by a preset default is the defect.

**Independent Test**: plan the brief and read the metre and its source.

**Acceptance Scenarios**:

1. **Given** "waltz in 4/4", **When** planned, **Then** metre 4/4, source explicit (a plan with 3/4 from the preset is rejected).
2. **Given** "a song in 4/4" with the folk waltz preset chosen by hand, **When** generated, **Then** the song is in 4/4.

### User Story 2 - An omitted metre is inherited and labelled so (Priority: P1)

"waltz" gives 3/4 because of the genre word; the source reads inherited, never explicit.

**Acceptance Scenarios**:

1. **Given** "waltz", **When** planned, **Then** metre 3/4, source inherited (3/4 labelled explicit is rejected), and the printed metre line says it was inherited from the genre word, not stated.
2. **Given** a brief with no metre and no metre-bearing genre word, **Then** 4/4, source default.

### User Story 3 - A length written in words sets the length (Priority: P1)

"two-minute waltz" makes a song of about two minutes; the length source reads explicit.

**Acceptance Scenarios**:

1. **Given** "two-minute waltz", **When** planned, **Then** the plan length is 120 seconds at the plan tempo (whole bars), source explicit (the preset length labelled explicit is rejected).
2. **Given** "three minutes of trance" or "ninety seconds of pop", **Then** 180 s and 90 s.
3. **Given** a brief without a length, **Then** the preset form's length, source inherited (default when no genre word chose the preset).

### User Story 4 - The take comparison columns (Priority: P2)

After generating, one line lists which controls were requested, inherited or defaulted, so two takes can be compared column by column.

**Acceptance Scenarios**:

1. **Given** "waltz in 4/4", **When** generated, **Then** the last line reads `prompt sources: requested meter 4/4; inherited length <n> bars; defaulted none`.

### Edge Cases

- A digit length and a word length in one brief: the digit length wins (it is read first, as today).
- A command-line option (--meter, --bars, --duration) sets a control: that control is requested, named with the option (`requested meter 3/4 (--meter)`).
- Words are read only as whole words; "two-minute", "two minute" and "two minutes" are the same; numbers one to twenty, thirty, forty, fifty, sixty, ninety; "a minute" and "half a minute" are not read (no number word).
- A stored request or brief replayed: no source labels and no word lengths; the plan is byte-identical to before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A plan made from a new brief MUST record, for the metre and the length, the source: explicit (stated as digits or number words), inherited (from the genre word or the chosen preset), or default (neither).
- **FR-002**: The sources MUST be saved with the plan only when recorded, read back unchanged, and refused with a typed error when a saved plan carries an unknown control or source; a plan without them loads as before.
- **FR-003**: A new brief MUST read lengths written in number words (FR Edge Cases list) before "minute(s)" or "second(s)", joined by a space or a hyphen.
- **FR-004**: The printed metre line MUST say "inherited from the genre word" when the metre came from a genre word, not "stated".
- **FR-005**: With the preset chosen by hand, a metre or length stated in the brief MUST win over the preset's (the length as the bar count of the brief's plan); without one, the preset's metre and form are inherited.
- **FR-006**: After every existing line, generate --prompt MUST print one sources line with the three columns requested / inherited / defaulted, each listing its controls with values or "none".
- **FR-007**: Stored requests and briefs replayed (not marked as a new brief) MUST plan byte-identically to before; nothing is sent and no provider is contacted.

### Key Entities

- **Control source**: control (meter, length) and source (explicit, inherited, default).

## Success Criteria *(mandatory)*

- **SC-001**: The three draft fixtures pass and their three failing fixtures are rejected.
- **SC-002**: 0 plan changes for replayed briefs in the check list (the prompts of the existing prompt checks and the draft prompts).
- **SC-003**: Every existing CLI prompt-field test keeps passing unchanged.

## Assumptions

- "Inherited" for the length means the preset form's length; with no genre word the fallback preset's form is "default".
- The read-back listing (DRAFT-02a, MG-3329) and tempo words (MG-1405, slot 6) are out of scope.
- Goldens: no golden prompt holds "waltz" metre text or a word length (checked in research); the printed waltz line changes only for prompts with the waltz word and no digit metre.
