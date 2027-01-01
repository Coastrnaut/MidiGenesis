# Feature Specification: "Delete words" says where the same words remain

**Feature Branch**: `feat/mg-4496-4498-audit`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4521: ""Delete words" says where the same words remain: saved plan and session brief, so later archives carry them (MG-450; privacy); better: it deletes them there too when asked."

## The fault in this version (read on 2026-12-23, not run)

The History tab of the Composer lists the requests of a song. "Delete words" erases the text of one entry. The question before it says only that the words are erased from the history. The answer says that earlier
copies may exist in drafts, backups and archives "made before the deletion". But a request that became a song plan also stands, word for word, in the saved plan and in the composer session that was started from it.
Those copies stay in the song, so an archive that is made after the deletion still carries the words. A person who deletes private words before sharing a song is told the opposite.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default; all are reversible.

- Q: Does the message name copies only when this request really has some? → A: No, always, with "can". A check could miss a copy (a plan that was edited afterwards), and a wrong "none" is the worse error (Edge Cases).
- Q: Does the question name the places, or only the answer? → A: Both. The person decides at the question (FR-001).
- Q: Are the copies deleted too when the person asks? → A: Not in this feature; it needs a design of its own (Assumptions).

### Session 2026-12-31

- Q: Which words? → A: Research's question and answer of 2026-12-25, word for word; the guide says the same. "Request" becomes "entry", since the list also holds briefs that were sent with "Ask AI for a plan" (MG-4806).
- Q: Is the default button changed here? → A: No. MG-4864 made No the default on main; FR-005 is tested here.
- Q: Erasing the copies? → A: A new id (research).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I know what is still in the song before I share it (Priority: P1)

A person wrote a private name into a request, had a plan made from it, and now wants to share the song. They press "Delete words". The question tells them before they decide that the words stay in the brief, in saved
plans and in composer sessions, and that a later archive contains them. The answer says it again.

**Why this priority**: the person relies on this message when they share a song.

**Independent Test**: make a request, save a plan from it, delete the words of the request, read the question and the answer, and read the plan.

**Acceptance Scenarios**:

1. **Given** a request with a saved plan, **When** the person presses "Delete words", **Then** the question names the brief, the saved song plans and the composer sessions as places where the words stay, and says that
   later archives contain them.
2. **Given** scenario 1, **When** the person says yes, **Then** the entry's words are erased from the history as before, and the answer names the same places.
3. **Given** scenario 1, **When** the person says no, **Then** nothing is deleted, as before.
4. **Given** the privacy guide, **Then** its text about "Delete words" says the same.

### Edge Cases

- A request that never became a plan: the sentence speaks of copies that can exist, so it stays true.
- The person wants the copies gone too: this feature doesn't delete them (Assumptions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The question before the deletion MUST name the places in the song where the same words can stay, and MUST say that later archives contain them.
- **FR-002**: The answer after the deletion MUST name the same places, and MUST NOT limit the remaining copies to those made before the deletion. The answer MUST say why the copies stay.
- **FR-003**: What is deleted MUST NOT change: the words of the chosen entry, nothing else.
- **FR-005**: No MUST be the default button and the answer for Enter, Escape and the close button.
- **FR-004**: The privacy guide MUST say the same as the question and the answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The question, the answer and the guide each name all five places in the song (other history entries, brief, saved song plans, composer sessions, title or folder name) and the later archives: 0 omissions.
- **SC-002**: 0 other records of the song differ after the deletion from what they were with the version before.

## Assumptions

- Saved plans and sessions are history that is only ever added to. Erasing words inside them would break the check that each record is unchanged, so deleting there needs a design of its own and its own id.
  The ledger's "better" part is therefore not built here.
