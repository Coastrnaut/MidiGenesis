# Feature Specification: MG-306 DAW editing research

**Feature Branch**: `306-mg-306-daw-editing-research`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-306 DAW editing research: Compare documented Ableton multi-clip and Cubase multi-part editing, plus other relevant DAWs. Document conventions and alternatives without copying assets or proprietary code."

## Clarifications

### Session 2026-11-30

Answered autonomously with documented, reversible defaults; no owner approval implied.

- Q: Which conventions must the comparison cover at minimum? → A: Eight: active/target layer, context (ghost) display, edit scope control, switching the active layer, locks, insertion target for new notes, view/selection history versus undo, and versions/alternatives/backups; audition/preview is a ninth optional row.
- Q: How is "unverified" marked when Logic Pro is mentioned? → A: Any table cell or sentence citing S322 must contain the word "unverified"; the Logic column may otherwise read "not documented in pages read".
- Q: What counts as copying? → A: Reproducing vendor screenshots, icons, artwork, manual sentences or code; naming features and paraphrasing behaviour is allowed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Piano-roll designer chooses conventions (Priority: P1)

The designer of the layered piano roll (MG-407..MG-431) and versions (MG-377..MG-391) reads a side-by-side
comparison of how established DAWs document multi-track note editing (active layer, context/ghost display, edit
scope, switching, locks, insertion target, view history, alternatives/backups, audition) and the MidiGenesis
decision for each convention with its owning features.

**Why this priority**: Musicians coming from DAWs expect familiar behaviour; deviations must be deliberate.

**Independent Test**: The comparison table has a row per convention with at least four DAW columns, a MidiGenesis
decision, sources and features.

**Acceptance Scenarios**:

1. **Given** the note, **When** the designer looks up "edit scope", **Then** they see how each documented DAW scopes
   edits, the chosen MidiGenesis default and the alternative considered.

### User Story 2 - Reviewer checks provenance and copying (Priority: P2)

A reviewer confirms every DAW statement cites an official manual or release-note source with exact section, that a
source whose body could not be read is marked unverified wherever used, and that the note states nothing was copied.

**Independent Test**: Checker fails if a convention cell relies on an unverified source without saying so, or the
no-copy statement is absent.

### User Story 3 - Alternatives are explicit (Priority: P3)

The note lists alternatives with trade-offs and the decision, so later features can revisit them.

### Edge Cases

- A vendor page cannot be read (Logic Pro): record as bibliographic only; no design decision may depend on it.
- A behaviour is not documented on the pages read: write "not documented in pages read", never guess.
- Versions differ (Bitwig guide vs 6.0 release notes): record both with versions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The note MUST include a convention comparison table with at least 8 conventions and columns for
  Ableton Live 12, Cubase Pro 16, Bitwig Studio, FL Studio and Logic Pro, plus MidiGenesis decision, sources and
  features (MG-302..MG-581).
- **FR-002**: At least four DAWs MUST be backed by sources read at official-page level.
- **FR-003**: Any use of a bibliographic-only source MUST be marked "unverified" on the same line.
- **FR-004**: The note MUST include an alternatives table (option, description, benefits, costs, decision).
- **FR-005**: The note MUST contain the explicit statement that no vendor screenshots, icons, artwork, manual text
  or code are reproduced.
- **FR-006**: Sources S320-S325 MUST be registered with Round 3 fields.
- **FR-007**: Common rules: sections, evidence-status marker, no observed-user wording.

### Key Entities

- **Convention row**: convention, per-DAW behaviour, decision, sources, features.
- **Alternative row**: option, description, benefits, costs, decision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 8 conventions compared across 5 DAW columns; at least 4 DAWs verified at official-page level.
- **SC-002**: 100% of convention rows cite registered sources and owning features.
- **SC-003**: Zero unmarked uses of unverified sources.
- **SC-004**: Negative self-test detects missing no-copy statement, unmarked unverified source, too few conventions and
  missing decision.

## Assumptions

- Vendor manuals describe intended behaviour, not usability evidence.
- Only official vendor documentation is used; forum posts are excluded from decisions.
- Logic Pro specifics remain unverified until fetched in a browser by the lead or owner.
