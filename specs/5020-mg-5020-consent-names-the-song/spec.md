# Feature Specification: The consent question names the song by its title

**Feature Branch**: `feat/mg-5020-consent-names-the-song`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5020 (value 4): the consent question for the Claude API shows the song's internal id instead of its title.

## Words

- **Consent question**: the question "Allow the Claude API for the song ...?" before the first paid request of a song.
- **Internal id**: a long row of letters and digits that names the song inside the program.

**The gap today** (read in the code): the question shows the internal id. The person can't tell which song the paid requests are for.

## Clarifications

### Session 2026-12-26

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Do the other words of the question change? → A: No. Only the name between the quotation marks changes.
- Q: Does a new title need a new consent? → A: No. The consent belongs to the song, not to its title.
- Q: What if a title is very long or holds line breaks or markup? → A: It is shown as plain text on one line. After 120 characters it is cut and ends with "...". The model, the key and the costs stay visible.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows which song it is (Priority: P1)

A person sends the first request for a song. The question names the song as the person named it.

**Why this priority**: it is the whole feature.

**Independent Test**: send a first request for a song with a title and read the question.

**Acceptance Scenarios**:

1. **Given** a song with a title and no consent yet, **When** the person sends a request, **Then** the question holds the title and not the internal id, and every other word is as before.
2. **Given** a song without a title, **When** the person sends a request, **Then** the question shows the same name as before this feature.
3. **Given** a consent and a new title, **When** the person sends again, **Then** there is no new question.
4. **Given** two songs with the same title, **When** the person allows one, **Then** the other song asks its own question.

---

### Edge Cases

- A title of spaces only counts as no title.
- A title with line breaks or tabs: each becomes one space.
- A title that looks like markup is shown letter by letter.
- A title that holds the quotation mark: shown as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The consent question MUST name the song by its title. The other words, their order and the line breaks MUST stay as they are.
- **FR-002**: For a song without a title the question MUST show what it shows today.
- **FR-003**: The consent MUST stay tied to the internal id. A new title MUST NOT end a consent, and an equal title MUST NOT give one.
- **FR-004**: The question MUST be shown as plain text. The title MUST stand on one line and be cut after 120 characters with "..." at the end.
- **FR-005**: The stored consent record and the comparison of the question's words with it MUST NOT change. No record is written that wasn't written before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 1 out of 1 questions for a song with a title the person reads the title (today 0).
- **SC-002**: 0 consents given before this feature are asked for again because of it.
- **SC-003**: No title can hide or change the lines about model, key and cost.

## Assumptions

- The title is known to the part that sends: since MG-4776 it is handed over with each send.
- The question for Claude Code (subscription) names no song and isn't changed.
