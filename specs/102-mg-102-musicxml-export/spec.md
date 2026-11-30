# Feature Specification: MG-102 MusicXML export

**Feature Branch**: `main` (spec directory `102-mg-102-musicxml-export`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-102 MusicXML export: Implement notation-oriented MusicXML for supported notes, meter, key and parts; report unsupported expression. Acceptance: Validate XML schema and known score fixtures."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Schema validation? → A: Structural partwise validation and well-formedness are implemented; validation against the official MusicXML XSD needs the W3C XSD, which is not available offline.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - MusicXML export (Priority: P1)

Notation-oriented MusicXML for notes, meter, key and parts with ties across barlines; unsupported expression is reported.

**Why this priority**: Production export/preview requirement.

**Independent Test**: Well-formed (QXmlStreamReader); key/time/ties fixture; structural checker passes; unsupported list non-empty for performed songs.

**Acceptance Scenarios**:

1. **Given** a note crossing a barline, **When** exported, **Then** tied start/stop

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MusicXML MUST be well-formed and structurally valid.
- **FR-002**: Unsupported expression MUST be reported.
- **FR-003**: Formal XSD validation MUST be performed before claiming schema validity.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Fixture passes; XSD pending.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.

## Schema validation update (2026-11-30)

The owner approved obtaining the official MusicXML 4.0 XSD. Exported MusicXML is now validated against it with
MSXML 6 (part of Windows, offline) in CTest `export.musicxml_xsd`; a deliberately invalid copy must be rejected.
