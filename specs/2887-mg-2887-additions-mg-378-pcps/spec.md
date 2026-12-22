# Feature Specification: MG-2887 An edited AI draft is tracked through approval

**Feature Branch**: `feat/r7-g026-workspace`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "Additions to MG-378: an AI draft that the musician edits before approving is tracked; the approval version attributes both the original source and the human edit and approval, without the raw prompt."

## Context

MG-378 records who made each version. An AI role proposes a draft on a draft branch (agent patch, with its provider); the
person approves it onto the main line (approval, with the provider as source). When the person changes the draft before
approving (moves a note, fixes a chord), the approval version today looks the same as an unchanged approval: nothing says
which draft it came from or that the person changed it. Credits, history and later audits cannot tell AI material from the
person's edit.

## Clarifications

### Session 2026-12-21

- Q: Which content fingerprint is compared to decide "edited"? → A: The envelope hash already stored with each version (the draft version's and the approval's result hash); equal hashes mean unchanged.
- Q: Is the draft's fingerprint stored or looked up when read? → A: Stored with the approval, so the attribution stays readable and checkable even if the draft branch is later deleted; when the draft version still exists its stored hash must match it, else the record is reported damaged.
- Q: Does the draft source replace the provider on the approval? → A: No; both are kept. The provider stays optional exactly as MG-378 defines it.
- Q: Where is the new attribution shown? → A: In the version attribution (revision metadata) every reader uses; display in the studio history is unchanged in this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An edited draft is credited to both (Priority: P1)

The harmony role proposes a calmer bridge as draft version D. The musician changes two notes of it and approves. The
approval version names draft D (and D's provider), and says the person edited the draft before approving.

**Why this priority**: it is the ledger acceptance (AC-1).

**Independent Test**: in the MG-378 fixture, approve an edited copy of the agent draft naming the draft; the approval's
attribution names the draft version, the draft's content fingerprint, the provider, the person as author, and "edited
before approval"; no prompt text is stored.

**Acceptance Scenarios**:

1. **Given** an agent draft D with provider P, **When** the person approves an edited copy naming D, **Then** the
   approval's attribution has author the person, operation approval, provider P, draft source D with D's content
   fingerprint, and edited = yes.
2. **Given** the same draft approved unchanged naming D, **When** its attribution is read, **Then** edited = no.
3. **Given** any approval, **When** every stored record of the workspace is searched, **Then** the prompt text sent to
   the provider is found nowhere.

---

### User Story 2 - Nothing changes for other versions and older songs (Priority: P1)

Approvals that name no draft, every other kind of version, and songs saved before this feature read exactly as before,
and their stored records are byte-identical.

**Why this priority**: the workspace rule: optional additions leave older records and their hashes unchanged.

**Independent Test**: the existing MG-378 oracle table passes unchanged; a version record written without the new field
is read with no draft source; the new field is written only by approvals naming a draft.

**Acceptance Scenarios**:

1. **Given** an approval without a draft source, **When** stored, **Then** its record has no draft field (same bytes as before).
2. **Given** a draft source on a manual edit or an agent patch, **When** committed, **Then** it is refused and nothing is stored.
3. **Given** a draft source naming a version that does not exist, **When** committed, **Then** it is refused.
4. **Given** a stored record whose draft field is damaged, **When** read, **Then** the attribution read fails as damaged,
   never half-read.

### Edge Cases

- The draft version is on another branch (the usual draft branch) or on the same branch: both are allowed; it must exist.
- The draft named is not an agent patch (a person's own draft): allowed; the attribution names it and its author type is
  read from its own record.
- "Edited" compares content fingerprints of the draft and the approved version; the same content gives edited = no.
- Undo, redo, restore and merge never carry a draft source.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An approval MAY name the draft version it came from; only approvals may (others refused with
  `ws.service.draft_source`), and the version must exist (refused with `ws.service.draft_source`).
- **FR-002**: The approval's stored attribution MUST then keep the draft version and its content fingerprint, in the same
  transaction as the version.
- **FR-003**: Reading the attribution MUST report the draft version, its fingerprint and whether the approved content
  differs from it (edited before approval).
- **FR-004**: The attribution MUST still name the person as author and the provider as source; no prompt, transcript or
  credential is stored.
- **FR-005**: Records without the field (other versions, older songs) MUST be written and read exactly as before.
- **FR-006**: A damaged draft field MUST be reported as a damaged record.

### Key Entities

- **Draft source**: draft version id and its content fingerprint; derived: edited before approval (yes/no).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, the edited approval reports draft D, D's fingerprint, provider P and edited = yes; the
  unchanged approval edited = no (2 of 2).
- **SC-002**: The prompt sentinel is found in 0 stored records.
- **SC-003**: The existing MG-378 oracle rows are unchanged; planted faults (edited computed against the wrong version,
  draft source accepted on a manual edit) fail the test.

## Assumptions

- The field is named `draft_source` in the version's commit record, written only when set (as MG-1236's `plan_origin`).
- The studio's approval flow passing the draft id is a later step for the caller; this feature adds the service rule and
  the record, which every front end uses.
