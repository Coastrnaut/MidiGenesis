# Feature Specification: A consent counts only for the text the person saw (MG-4437)

**Feature Branch**: `feat/mg-4436-4438-shown-offline`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "The consent of the tab AI verbs for the Claude API is compared with its text as in MG-4374, and a test notices a changed provider consent
whose number wasn't raised. No consent wording changes; those are the owner's texts." Lead, 2026-12-23. Both gaps were found by MG-4374.

**The gap today**: two kinds of stored consent can outlive the text that they were given for.

1. **AI verbs with the Claude API.** The person allows it once for a song. What is stored names the model, the key and the cost limit, but not the text.
   If the text changes, the old yes still counts.
2. **Model providers** (the Claude API elsewhere in the studio, a server the person approved). Each stored yes carries the number of its text, and the
   number is raised by hand when the text changes. Nothing notices when somebody forgets it. And for the Claude API and approved remote servers raising
   the number would not help: a yes without a number is read as a yes to the newest text.

Up to today the text for the AI verbs has never changed. One provider text has changed without a new question, on 2026-12-03: the statement in the window that connects the Claude API
got the words "or the model pinned in the settings". Nobody was asked again; numbers came later (MG-1196).

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Must the change of 2026-12-03 be asked again now? → A: Not with this feature. It would ask every person who uses the Claude API again, for words
  that name no further data; it is reported to the lead (Assumptions).
- Q: Does a provider yes get a fingerprint too? → A: No, the number stays and a test watches it (FR-006, Assumptions).
- Q: Which parts of the AI verbs question are left out of the fingerprint? → A: The amount of the single request and the song's name (FR-003).
- Q: Which texts are watched? → A: Every text whose yes is stored for a provider: the question in its four forms and the statement in the window that
  connects the Claude API (FR-006, SC-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A changed text asks again before the AI verbs send (Priority: P1)

A person allowed the Claude API for a song. A later version of the program says something else in that question. Before the next send it asks again.

**Why this priority**: a yes counts for what the person read, not for what came later.

**Independent Test**: allow it for a song, replace the stored trace of the text by that of another text, send again.

**Acceptance Scenarios**:

1. **Given** a yes for a song that was given for another text, **When** the person sends an AI verb request through the Claude API, **Then** the
   question appears with today's text before anything is sent.
2. **Given** a yes from a version of the program that stored no trace of the text, **When** the person sends, **Then** the question appears once.
3. **Given** the question, **When** the person says no, **Then** nothing is sent and nothing is stored.
4. **Given** a yes to today's text, **When** the person sends again, also after a restart, **Then** no question appears.

---

### User Story 2 - A changed provider consent cannot slip through (Priority: P1)

Whoever changes the text of a provider consent learns at once that its number must be raised, and raising it makes the program ask everybody again.

**Why this priority**: today both steps depend on memory, and the second does not work for the Claude API.

**Independent Test**: change one word of each text; then raise a number and read a yes that was stored without one.

**Acceptance Scenarios**:

1. **Given** a changed text of a provider consent with its old number, **When** the tests run, **Then** one of them fails and says which number to raise.
2. **Given** a stored yes without a number, **When** the number of its text has been raised, **Then** the yes does not count and the person is asked.
3. **Given** today's texts and numbers, **When** the person uses a provider that they allowed, **Then** nothing is asked again.

### Edge Cases

- The amount of a single request ("worst case of this request") and the song's name differ from send to send. They are no change of the text.
- A changed model or cost limit asks again, as today. A changed key does not ask again today (every key has the same label);
  that is MG-4337.
- The stored yes can't be read: it does not count, as today.
- A yes imported from the settings of a very old version counts as given for the first text.
- The question for a server on this computer may hold a note about that server's own log. It depends on the computer, so the watch leaves it out.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A yes for the AI verbs with the Claude API MUST be stored with a fingerprint of the text that was shown, and MUST count only while the
  fingerprint fits today's text for the same model and cost limit (a changed key does not ask again; MG-4337).
- **FR-002**: A stored yes without a fingerprint MUST NOT count.
- **FR-003**: The amount of the single request and the song's name MUST NOT be part of the fingerprint.
- **FR-004**: The question and the check inside the send MUST use the same text from one place.
- **FR-005**: After a no, nothing MUST be sent or stored.
- **FR-006**: A test MUST fail when the text of a provider consent changes and its number does not. It covers the question for the Claude API, for an
  approved remote server, for an approved server on another computer of the local network and for a server on this computer, and the statement in the window that connects the Claude API.
- **FR-007**: A stored provider yes without a number, also an imported one, MUST be read as given for text number 1, whatever today's number is.
- **FR-008**: What is stored today for a provider yes MUST stay byte for byte the same, and today's provider consents MUST keep counting.
- **FR-009**: This feature changes no wording of any consent; a wording changed elsewhere gets a higher number.
- **FR-010**: The privacy guide MUST say that a changed text asks again also for the AI verbs with the Claude API.
- **FR-011**: The tests MUST contact no provider.

### Key Entities

- **Yes for a song (AI verbs, Claude API)**: model, key label, cost limit, time; new: fingerprint of the text.
- **Yes for a provider**: provider, address, model, time; number of the text when it is above 1.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a change of the text, 100% of the first sends for each song ask; 0 requests are sent on an old yes.
- **SC-002**: With an unchanged text, 0 further questions after the first yes, also after a restart.
- **SC-003**: 5 of 5 provider consent texts are watched; a changed word in any of them makes a test fail.
- **SC-004**: This feature changes 0 words of the consent texts; a sentence that another feature adds (MG-4342) comes with a higher number.
- **SC-005**: The question and the check inside the send read one text (FR-004); 0 provider contacts in the tests (FR-011).
- **SC-006**: docs/guides/privacy-security.md says that a changed text asks again also for the AI verbs with the Claude API (FR-010).

## Assumptions

- Everybody who allowed the Claude API for AI verbs is asked once more per song after this change, because their yes has no fingerprint. The same
  happened with MG-4374 for Claude Code. It costs one click.
- The text number stays the way for provider consents. A fingerprint there would ask everybody once more without a changed text.
- The change of 2026-12-03 stays without a new question. Raising the number later is one step after this feature, and then it works (FR-007).
- A test cannot stop somebody who changes the text and the test together on purpose. It makes forgetting impossible, and its message says what to do.
- Which public page names this behaviour: `docs/guides/privacy-security.md`. It changes (FR-010).
