# Feature Specification: A changed consent text asks again (MG-4374)

**Feature Branch**: `feat/mg-4374-consent-texts`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "The studio's consent for Claude Code stores a hash of its wording, but never compares it, so a later change of the text would silently
be covered by an old consent. A stored consent with another wording hash, or without one, doesn't count and the person is asked; the same text
doesn't ask again." Ledger row MG-4374. It must be on main before any consent text is changed (MG-4398).

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Which text is compared when Claude Code writes the same version number in another way? → A: Today's text filled with the version and model as
  the entry stores them; whether version and model still fit is decided by the older rules (FR-001, FR-007).
- Q: Is the person told that the text has changed? → A: No. The question shows the whole new text; an extra sentence would be a new text for the
  owner (FR-008).
- Q: Are old entries removed? → A: No. They stay without effect until the person answers for that song (FR-004, FR-005).
- Q: What if the text goes back to an earlier wording? → A: A yes that was given to exactly that wording counts again, because the person did read
  it (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new text needs a new yes (Priority: P1)

A person allowed Claude Code for a song. A later version of the studio says something new in the consent text. The old yes was given to the old
text, so the person must see the new text and decide again before anything is sent.

**Why this priority**: it is the purpose. Without it a person is bound to words they never saw.

**Independent Test**: a stored consent whose stored fingerprint belongs to another text; press **Send** in the send window.

**Acceptance Scenarios**:

1. **Given** a stored consent for this song, version and model whose fingerprint belongs to another text, **When** the person presses **Send**,
   **Then** the consent question with today's text appears before anything is started.
2. **Given** the same, **When** the person refuses, **Then** nothing is started and nothing is sent, and the next **Send** asks again.
3. **Given** the same, **When** the person allows it, **Then** the yes is stored; once the usage is shown, the next **Send** sends and does not ask.
4. **Given** a stored consent without a fingerprint, **When** the person presses **Send**, **Then** the question appears as in scenario 1.

---

### User Story 2 - The same text does not ask again (Priority: P1)

A person who allowed today's text is not asked at each send or after each start of the studio.

**Why this priority**: a question that comes back without reason teaches people to click it away.

**Independent Test**: allow once, close the route, load it again from its settings file, press **Send**.

**Acceptance Scenarios**:

1. **Given** a consent given to today's text, **When** the studio starts again and the person presses **Send**, **Then** no question appears.
2. **Given** the same, **When** Claude Code only writes its version in another way (the same version number), **Then** no question appears.

---

### User Story 3 - No way around the question (Priority: P1)

The send itself checks the consent too, not only the window.

**Why this priority**: a second way that accepts the old text would make the first check worthless.

**Independent Test**: call the send without the window while the stored consent belongs to another text.

**Acceptance Scenarios**:

1. **Given** a stored consent for another text, **When** a send starts without the question, **Then** it is refused with `consent.required` and
   nothing is started.

### Edge Cases

- The consent was withdrawn: it does not count, whatever its fingerprint.
- Another version number or another model: asks again, as before.
- The fingerprint is there but damaged (cut, other letters): it differs from today's, so it does not count.
- Old entries stay in the settings file until the person answers; a new yes replaces the entry of that song only.
- The text returns to an earlier wording: a yes that was given to exactly that wording counts.
- The settings file cannot be read: Claude Code is not chosen, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A stored consent for Claude Code MUST count only when its fingerprint equals the fingerprint of today's consent text, filled with the
  version and the model that the entry names.
- **FR-002**: A stored consent without a fingerprint MUST NOT count.
- **FR-003**: When the consent does not count, the send window MUST ask with today's full text before any program is started for this send (the earlier
  `--version` and `--help` send nothing), also before the usage report is read.
- **FR-004**: A refusal MUST start nothing and send nothing, and MUST store no yes and change no stored consent. A record without text (a line in
  `outcomes.jsonl`, the send's entry in a draft) names the refusal.
- **FR-005**: A yes MUST be stored with today's fingerprint, and the same text MUST NOT ask again, also after a restart.
- **FR-006**: The checks inside the send itself MUST follow the same rule and refuse with `consent.required`.
- **FR-007**: The rules for the version, the model and a withdrawn consent MUST stay as they are.
- **FR-008**: The consent text itself MUST NOT change with this feature.
- **FR-009**: The privacy guide MUST say that a changed consent text asks again.
- **FR-010**: The other stored consents of the program MUST be looked at for the same gap, and what was found MUST be written down in research.md. A
  gap that needs more than this comparison is reported, not repaired here.
- **FR-011**: The tests MUST use a stand-in for Claude Code; no real program and no provider.
- **FR-012**: The privacy guide MUST NOT say that answers are not in the song. It MUST say which parts of an answer the song itself holds, and which
  of them before the person accepts them (the lead, 2026-12-23: the sentence on main was wrong).

### Key Entities

- **Stored consent**: for one song: the version of Claude Code, the model, the time, the fingerprint of the text and whether it was withdrawn.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a change of the text, 100% of the first sends for each song ask with the new text; 0 are sent on an old yes.
- **SC-002**: With an unchanged text, 0 further questions after the first yes, also after a restart.
- **SC-003**: 0 program starts and 0 sends after a refusal.
- **SC-004**: This feature alone changes 0 bytes of the consent text (FR-008); 0 tests start the real program or reach a
  provider (FR-011).

## Assumptions

- Entries without a fingerprint can only come from a damaged or hand-made file, because every version of this feature stored one. Asking again is
  the careful choice.
- The question does not explain that the text has changed; the person reads the new text. An explanation would be a new text for the owner.
- This feature is about the consent of the studio for single sends with Claude Code. The approval of a song batch is a different record: it
  belongs to one exact plan (MG-4397 keeps approved plans valid).
- Which public page names this behaviour: `docs/guides/privacy-security.md`, section "Claude Code (subscription)", **Your consent**. It changes, and so do
  **What is kept** there and the lines about Claude Code in the lists of kept text (FR-012).
