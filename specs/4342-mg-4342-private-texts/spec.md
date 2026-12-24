# Feature Specification: Public texts say what is true about private parts (MG-4342)

**Feature Branch**: `spec/mg-4303-private-marks` (shared with MG-4303)

**Created**: 2026-12-23

**Status**: Approved (owner's yes of 2026-12-23 to MG-4303, stage 1)

**Input**: Part F of MG-4303: "public pages and program texts say exactly what is true after stage 1; unused code on private parts goes."

The table "Public texts" of [MG-4303](../4303-mg-4303-private-marks/spec.md) lists the pages.

## Clarifications

### Session 2026-12-23

- Q: May a page describe stage 2 as planned? → A: No. The pages say what the program does now and nothing more.
- Q: What happens to the parts of the library that were written for an earlier idea of private bars and that no window or command uses? → A: They stay. The open item MG-3941 (the payload window lists the bars left out) names them as its core, and an open item is preserved. No page and no text of the program names them as the protection of private parts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read what private means (Priority: P1)

A person reads the privacy page before marking a track and knows what is protected and what isn't.

**Why this priority**: today's page promises something the program didn't do.

**Independent Test**: compare each sentence on private parts with a test that shows it.

**Acceptance Scenarios**:

1. **Given** the privacy page, **When** the person reads it, **Then** it says that a song with any mark isn't used by any AI feature or connected assistant, that this also holds for models on this computer, and how to set and remove a mark.
2. **Given** the same page, **When** the person looks for the limits, **Then** it says that the file isn't encrypted, that exports are complete, that a MIDI file carries no mark, that earlier sends can't be taken back, and that an assistant with access to the files can read them.
3. **Given** the program's settings and consent texts, **When** they mention private parts, **Then** they say the same.

### Edge Cases

- A page not in the table mentions private tracks: a check over all public pages finds it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The privacy guide MUST state the behaviour after stage 1 and the limits of MG-4303 FR-004 and FR-034. The other pages of the table MUST say what holds for their part and link to it; the threat register MUST name the check before the send as the defence. No page announces stage 2.
- **FR-002**: Program texts on private parts (settings, consent question, introduction of the servers) MUST say the same. "Private part" is used only for marks; e-mail addresses, file paths and keys are called "personal details" or by their kind. The consent texts of the Claude API and of model servers MUST hold the sentence "A song with a part marked private is never sent." The consent text of Claude Code is the owner's and is not changed by this feature; its words on private marks are open.
- **FR-002a**: No text of the AI settings MUST say that nothing leaves the computer while a route that the text doesn't cover can send.
- **FR-003**: No page, program text or entry of the threat register MUST name the unused library parts for private bars (listed in the plan) as the protection of private parts. The parts themselves MUST say that private marks are held elsewhere. They stay for the open item MG-3941.
- **FR-004**: A test MUST fail when a page returns to a promise that isn't kept.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the pages in the table are changed or named as already true.
- **SC-002**: Every sentence on private parts is covered by a named test or is a plain limit.
- **SC-003**: The planted old sentence makes the test fail.

## Assumptions

- Texts for people are in plain English; the command pages follow the form of the existing ones.
