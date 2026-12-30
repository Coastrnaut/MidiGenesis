# Feature Specification: No request without a record of its end

**Feature Branch**: `feat/mg-5228-claude-code-send-record`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5228: "A failed call record stops the next send, and a Claude Code request under way leaves a record." Split from MG-4666.

## Clarifications

### Session 2026-12-29

- Q: What already exists? → A: On Claude Code a call record that could not be saved is said beside the answer and holds the next send until it is saved (MG-4707, MG-4774). On the Claude
  API a record that can't be opened refuses the send; a record that can't be closed is passed over without a word. A Claude Code call has no record of its own song until it has ended.
- Q: When does a record that could not be closed hold the next send on the Claude API? → A: Every next send of the studio, for any song, until the line is saved. A new try saves it
  first. This is the rule of Claude Code (FR-002).
- Q: Which requests to the Claude API are held? → A: Those of the AI verbs, the brief, Write and the New song window. Generate > Compose and the AI roles go another way and keep records of their own; an unsaved
  line here doesn't hold them, and this feature changes nothing there.
- Q: Does an unsaved call record of Claude Code hold a second window too? → A: No, only its own window, as before (MG-4707). The start record of the second window's call must be saved first, so a full disk or a locked
  folder stops it as well. What can get through is one call whose own record can be written, and Claude Code books no amount of money. The Claude API holds every window, because each request there costs money.
- Q: Is an amount held for the refused send? → A: No. The look comes before an amount is reserved and before any question to the person, so nothing has to be given back.
- Q: The record was deleted or replaced by the person meanwhile. Does the kept line hold the sends for good? → A: No. A record that is gone has its own refusal for its own song
  (rulings 367 and 451). A new record that doesn't know the call takes no line about it; the kept line is let go.
- Q: A Claude Code call whose end isn't known: how often is it named? → A: Once, in a window that asks and can write; a note says that it was told. It holds no money, so there is nothing
  to decide later. A window that only reads, or that asks nothing, names it and notes nothing; its notice doesn't say that the call is listed only once.
- Q: A call that still runs in another window of the studio? → A: It is not named as ended. The studio can tell a running call from one that was cut off.
- Q: A Claude Code call from the New song window belongs to a song without a folder. Which song shows it? → A: The next one that is opened, as for the Claude API (ruling 450).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lost end of a Claude API call is said and holds the next send (Priority: P1)

A person sends a request with the Claude API. The answer comes, but the line that closes the call's record can't be saved, for example because the disk is full. The studio says so beside
the answer. The next request isn't sent as long as the line can't be saved. When it can be saved again, the next try saves it and goes on.

**Why this priority**: each send costs money. Today the studio goes on paying without records, and the person doesn't know.

**Independent Test**: make the record file read-only while an answer arrives, then send again; make it writable and send a third time.

**Acceptance Scenarios**:

1. **Given** an answer has arrived and its closing line can't be saved, **When** the result is shown, **Then** the answer is there and the status says that the record of this call couldn't be saved.
2. **Given** that line is still not saved, **When** the person sends again, for this or another song, **Then** nothing is sent, no amount is held, no question is asked, and the refusal
   names the folder and what to do.
3. **Given** the record can be written again, **When** the person sends again, **Then** the missing line is saved first and the send goes on.
4. **Given** the line was saved later, **When** the song is opened again, **Then** that call isn't named as a request without a known end.

---

### User Story 2 - A Claude Code call that was cut off is named (Priority: P1)

A person sends a request with Claude Code. The computer or the studio stops while Claude Code works. The person starts the studio and opens the song. The studio says that a
call was started and that nothing shows how it ended.

**Why this priority**: such a call used up a part of the person's plan and may have an answer. Today only a counter went up by one, and nobody says which call it was.

**Independent Test**: end the program by force while a stand-in for Claude Code runs, then open the song.

**Acceptance Scenarios**:

1. **Given** the studio was ended by force during a Claude Code call, **When** the song is opened, **Then** a notice names the call with its time, number and model, and says that the studio
   didn't send it again.
2. **Given** the person closed that notice, **When** the song is opened again, **Then** the call isn't named again.
3. **Given** the record of a start can't be saved, **When** the person sends, **Then** Claude Code isn't started, no call is counted, and the refusal says why.
4. **Given** a call ended in the usual way (answer, failure or Stop), **When** the song is opened, **Then** no notice comes.
5. **Given** a call runs in one window, **When** a second window opens the song, **Then** it isn't named.

### Edge Cases

- The line about the answer fails and the closing line too: both are kept and saved in their order.
- The studio is closed while a line is still kept: it is tried once more then. If that fails too, the call is named at the next opening, as today: once too often, never silently lost.
- The studio is ended by force while a line is kept: the same.
- A window has the song open read-only: it shows the notice at each opening and notes nothing.
- Two windows of one studio: the kept lines of the Claude API belong to the program, so both windows hold and both can save them.
- The start was recorded, but Claude Code then wasn't started (the counter or the budget of proof runs couldn't be saved): the record says so, and nothing is named.
- The song was used with an earlier version: calls that ended before this version have no start record and are never named.
- The records can't be read: the status line says so; no call is made up.
- A damaged line in the start record costs only itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On the Claude API, when a line about the answer or the end of a call can't be saved, the result MUST say so beside the answer, in the words that Claude Code has.
- **FR-002**: The unsaved line MUST be kept, and each later send of the AI verbs, the brief, Write and the New song window MUST save it first. While that fails, the send MUST be refused before any question, amount or record, with the folder named.
- **FR-003**: Kept lines MUST be saved in their order, each at most once. They MUST also be tried when a song is opened for writing and when the window closes.
- **FR-004**: A kept line about a record that is gone MUST NOT hold a send of another song. A kept line about a call that a new record doesn't know MUST be let go.
- **FR-005**: Before Claude Code is started, the studio MUST save a start record of the call beside the song's call records: time, number, model, version, kind of request and the fingerprint of the text; never the text
  itself. If it can't be saved, nothing is started or counted.
- **FR-006**: The call record that is written at the end MUST name its start record. A start that didn't lead to a call MUST be marked so.
- **FR-007**: When a song is opened, the studio MUST name each Claude Code call of it, and of songs that had no folder, that has a start record, no end and isn't running. In a window that
  asks and can write, it is named once, and only there the notice says so.
- **FR-008**: The feature MUST NOT send or start anything by itself, and MUST NOT change the counting of calls or money.

### How each requirement is shown

Stand-ins only: a scripted answer in place of the Claude API, the test's own program in place of Claude Code. No network, no key.

| Requirement | Test | Before the change, by reading |
|---|---|---|
| FR-001 to FR-003 (route) | case `kept_closing_line` of `ai.budget.api_verb_route` | the second send goes out |
| FR-004 | case `kept_line_of_a_lost_record` of the same test | green at once for the first half; the second needs FR-002 |
| FR-001, FR-002 (window) | `apiLostRecordIsSaidAndHolds` | no word, the second send goes out |
| FR-003 (opening) | `openingSavesTheKeptLine` | the call is named as one without an end |
| FR-005 to FR-007 (real stop) | `killedCallIsNamedOnce` | nothing is named |
| FR-005 | `startNotSavedStartsNothing` | Claude Code is started |
| FR-006 | `endedCallsAreNotNamed`, `notStartedIsMarked` | no start record |
| FR-007 | `runningCallIsNotNamed`, `newSongCallIsNamed`, `readOnlyWindowMakesNoPromise` | nothing is named |
| FR-008 | each case above counts the sends and starts | - |

Planted faults for AC-5 (only after the owner's yes): leave out the look before the send (AC-1); leave out the saving of the kept line (AC-2); leave out the start record (AC-4).

### Key Entities

- **Kept line**: a line about a Claude API call that could not be saved. It lives in the running program only.
- **Start record**: one line per started Claude Code call, beside the song's call records, in the application's data folder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With an unsaved record line, 0 requests go out, and 0 amounts are held for them.
- **SC-002**: After the record can be written again, the first new try goes out, and the record holds each line exactly once.
- **SC-003**: After a stop by force during a Claude Code call, the first opening of the song names that call, and the second names none.
- **SC-004**: After 100% of the calls that ended, however they ended, no call is named.

## Assumptions

- It joins after MG-5231 (the answer is stored first) and MG-4803 (answers that weren't kept are named); both are in the base.
- Asking the person to send the request again, or to close a record, belongs to MG-4666. This feature only tells.
- A failed line in the budget of the Claude API is not part of this: the amount then stays held at its highest value, which is the safe side.
- Whether an answer was on its way when the studio stopped can't be known; the notice says so.
- The list of earlier sends shown when a private mark is set doesn't show the Claude Code calls of the AI panel at all: it looks in the song's folder, and they are recorded in the application's data folder. That is older
  than this feature and belongs to MG-5354, with the cut-off calls.
- The wording waits for the owner's yes.
