# Feature Specification: Two running programs do not undo each other in the Claude Code settings (MG-4321)

**Feature Branch**: `feat/mg-4321-cli-route-two-programs`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger row MG-4321: "COST and CONSENT. Two running programs write over each other's cli-route.json: an old pause limit, call cap, consent or call count can come back. A send also asks the usage hold before the program
check, which can take up to 60 seconds after an update."

## The fault today *(read, not reproduced)*

| # | What happens | Where |
|---|---|---|
| 1 | The file with the Claude Code settings is read once, when the window opens. After that the program trusts its own copy | `src/gui/ai_connection_wiring.cpp:166`, `src/qt/cli_studio_route.cpp:150-178` |
| 2 | Every change writes the whole copy: the choice, the limits, all consents, the call count and the log. What another program stored in the meantime is gone. A send writes too, because it counts | `src/qt/cli_studio_route.cpp:180-208`, `:733-734` |
| 3 | A consent that the person withdrew in one window still counts in the other, because that one looks at its copy. The same holds for "turned off", a lower pause limit and a lower call cap | `hasConsent` `:423-427`, `facts` `:528-549`, `send` `:637` |
| 4 | The settings page stores every field that it shows, also those that the person did not touch | `src/gui/cli_route_settings_panel.cpp:185-195` |
| 5 | Two programs count from the same old number: two calls get one number, and both can use the last call that the cap allows | `src/qt/cli_studio_route.cpp:722`, `:733` |
| 6 | At Send the hold for extra usage ("further sends could cost money") is asked first. Then an updated Claude Code is asked for its version and its help, up to 20 seconds each and the help twice. A hold that another run stores in this time is not seen; the last look before the start asks for the network mode, the consent and the figures, not for the hold | `src/qt/cli_studio_route.cpp:646`, `:656`, `:705-719`; `questionMs` in `include/midigenesis/qt/cli_studio_route.h:59` |

For its other AI settings the studio already follows a better rule, written in `docs/guides/ai-composer.md` ("Two windows or programs"): only the setting that you changed is stored, and the last change of the same setting counts. This feature brings the
Claude Code settings under the same rule.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Both windows change the same limit. Which counts? → A: The last change, as for the other AI settings. The page then says which value it replaced, so a raised limit is never a surprise.
- Q: What is "a change" on the settings page? → A: A field that the person touched since the page showed it, also if the value is the same again (the studio's present rule).
- Q: A consent is withdrawn in one window and given again in the other afterwards. Does it count? → A: Yes; it is the person's later word. The question is the same as today, word for word.
- Q: Does a withdrawal stop a send that is running in the other window? → A: No, as in one window today. It holds from the next start on.
- Q: The model was changed in another window after the preview. What is sent? → A: Nothing. The preview showed another model; the person prepares the send again.
- Q: What if the file cannot be read, or another program holds it, at the moment of a send? → A: Nothing starts. A limit or a consent that is not known is never taken from an old copy.
- Q: And if a withdrawal cannot be stored? → A: It holds in this window all the same, and the message says that other windows may still send.
- Q: A withdrawal could not be stored and holds only in this window. The next look at the file still finds the yes. Which counts here? → A: The withdrawal, until it is stored or the person allows it again in this window. The window tries to store it again with each next change.
- Q: How long does a window wait when another program holds the file? → A: At most 5 seconds; then it refuses. The other one holds it only while it reads and writes.
- Q: Is the usage hold also asked again directly before each song of a batch? → A: Not here. A batch reads the usage before each song and has another way of ending; the same gap after an update of Claude Code is named for the lead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What I forbid in one window holds in the other (Priority: P1)

A person has the studio open twice. In one window they withdraw the consent for Claude Code, turn it off, or lower the pause limit or the call cap. In the other window they press Send on a preview that is open there.

**Why this priority**: consent and spending. A withdrawn yes that still sends is the worst case.

**Independent Test**: two windows on one settings file and a stand-in for Claude Code that counts its starts.

**Acceptance Scenarios**:

1. **Given** both windows have the consent for a song, **When** it is withdrawn in the first and Send is pressed in the second, **Then** the second asks for the consent again; after "no" 0 programs were started.
2. **Given** a preview in the second window, **When** the pause limit is lowered in the first to a value under the shown usage, **Then** Send is refused with the new limit named and 0 starts.
3. **Given** the same, **When** Claude Code is turned off in the first window, **Then** Send is refused as "not the chosen AI" and 0 starts.
4. **Given** a send has started in the second window, **When** the consent is withdrawn in the first, **Then** the running send ends as today, its answer is kept, and it does not bring the consent back into the file.

### User Story 2 - A change in one window leaves the rest alone (Priority: P1)

The person lowers the pause limit in one window. Later they enter another model in the other window, whose page still shows the old limit, and press Apply.

**Why this priority**: the old limit comes back without a word, and the next sends go past it.

**Independent Test**: two settings pages on one file.

**Acceptance Scenarios**:

1. **Given** the first window stored the pause limit 60 %, **When** the second stores another model, **Then** the file holds the new model and 60 %, and the second page shows both.
2. **Given** the first window stored 60 %, **When** the person types 80 % in the second and presses Apply, **Then** 80 % holds, and the page says that another window had set 60 %.
3. **Given** the first window has a consent for song A, **When** the second gives the consent for song B, **Then** both are in the file.
4. **Given** the page was closed, **When** it is opened again, **Then** it shows what the file holds.

### User Story 3 - The calls of both windows are counted (Priority: P1)

The call cap is 5 and 4 calls were made. The person presses Send in both windows at the same time.

**Why this priority**: the cap is a limit that the person set for themselves.

**Independent Test**: two routes that start at the same moment, many times over, with a stand-in.

**Acceptance Scenarios**:

1. **Given** one call is left, **When** both windows start at the same time, **Then** exactly 1 program starts, and the other window says that the cap is reached.
2. **Given** no cap, **When** each window makes 3 calls in turn, **Then** the count is 6 higher and the numbers 1 to 6 each occur once.
3. **Given** both windows changed settings, **Then** the log holds the lines of both, each once.

### User Story 4 - A hold is seen up to the last moment (Priority: P1)

Claude Code has updated itself. The person presses Send; the program asks the new version about itself for some seconds. Meanwhile another run learns that the login now uses extra usage.

**Why this priority**: the send could cost money although the program knows better.

**Independent Test**: a stand-in whose version question takes some seconds, during which the hold is stored.

**Acceptance Scenarios**:

1. **Given** the hold is stored while the program is being checked, **When** the send is about to start, **Then** it is refused with the text of the hold, 0 requests, 0 counted calls.
2. **Given** the hold was stored before Send, **Then** it is refused before the program is asked anything, as today.

### Edge Cases

- The settings file is missing: Claude Code is not chosen, as today; nothing is sent. The count that this window knows is not lost when the person chooses it again.
- The settings file is damaged: a send is refused and the file stays as it is.
- Another program holds the file for longer than 5 seconds: a send is refused, a change on the page is not stored, and the page says so.
- A program of an older version runs beside the new one: it still writes the whole file. The new one reads what it finds and never lets the count go down.
- The model, the effort or the proof run was changed elsewhere after the preview: nothing starts; the message says what changed.
- One window only: the file has the same content as today after each step.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A change MUST store only what the person changed with it; everything else in the file MUST stay as the file holds it at that moment.
- **FR-002**: When both programs change the same setting, the last change MUST count, and the page MUST name the value of the other window that it replaced.
- **FR-003**: The choice of Claude Code, the consent, the limits, the cap and the count MUST be taken from the file for each preview, at Send and directly before the program starts.
- **FR-004**: The last check of the cap and the counting MUST be one step for all programs, so that they never start more calls than the cap allows.
- **FR-005**: The count MUST NOT go down and no call number may be given twice; the log lines of all programs MUST stay, each once.
- **FR-006**: If the model, the effort or the proof run in the file is not the one that the preview was made with, nothing may be started, and the message MUST ask for a new preview.
- **FR-007**: A given consent MUST be stored for the version and the model that the question named, and MUST leave the consents of other songs alone.
- **FR-008**: If the file cannot be read, stored or held at a send, nothing may be started, and the file MUST stay as it is. A withdrawal and a turning off that cannot be stored MUST hold in this window, and the message MUST say that other windows may still send. What the file still says does not undo them here.
- **FR-009**: The settings page MUST show what the file holds when it is opened and after each stored change; fields that the person has touched and not yet stored keep what they typed.
- **FR-010**: The usage hold MUST be asked at Send as today and again directly before the start. A refusal there starts nothing and counts nothing.
- **FR-011**: This feature MUST NOT add a question, a request or a start of Claude Code. A usage that is not known stays a reason to refuse, never 0 %.
- **FR-012**: Files of earlier versions MUST be read as before, and the file MUST keep its form.

### Requirement, test on the person's way, planted fault

| Requirement | Test on the person's way | Planted fault that turns exactly this test red |
|---|---|---|
| FR-001 (2.1, AC-1) | `otherLimitStaysWhenIStoreTheModel`: two settings pages, Apply in both | the whole copy is written (today) |
| FR-001 (1.4) | `runningSendBringsNoConsentBack`: withdrawn while the other window's send runs; the file is read afterwards | the count is stored with the old consents |
| FR-002 (2.2) | `replacedValueIsNamed` | the message leaves the other value out |
| FR-003 (1.1, AC-1) | `withdrawnConsentAsksInTheOtherWindow`: the preview dialog of the second window | the consent is taken from the copy (today) |
| FR-003 (1.2) | `lowerLimitHoldsInTheOtherWindow` | the limit is taken from the copy at Send and before the start |
| FR-003 (1.3) | `turnedOffHoldsInTheOtherWindow` | the choice is taken from the copy |
| FR-004 (3.1) | `lastCallStartsOnce`: two routes at the same moment, 50 rounds, starts of the stand-in counted | the count is read before the file is held |
| FR-005 (3.2, 3.3, AC-2) | `callsOfBothAreCounted`, `logKeepsBothWindows` | the count of the copy is written; the log of the copy is written |
| FR-006 | `otherModelNeedsANewPreview` | the model of the file is sent under the old preview |
| FR-007 (2.3) | `consentsOfTwoSongsStay` | the consents of the copy replace those of the file |
| FR-008 | `damagedFileStartsNothing`, `heldFileStartsNothing`, `unsavedWithdrawalHoldsHere` | the old copy is used when the file does not read; a file that is held is written all the same; the next look at the file brings the consent back |
| FR-009 (2.4) | `openedPageShowsTheFile`, `typedFieldIsKept` | the page is filled once; the page is filled anew over typed fields |
| FR-010 (4.1, AC-3) | `holdDuringTheProgramCheckStopsTheSend` | the hold is asked only before the program check (today) |
| FR-010 (4.2) | `holdBeforeSendAsksNoProgram` | the first look is dropped |
| FR-011 | `nothingNewIsStarted`: starts and questions of the stand-in in a plain send, before and after | the file's new values start a second look at the program |
| FR-012 | `oneWindowWritesTheSameFile`: the file after each step against a stored one; a file of today's version is read | a field is left out |

### Key Entities

- **Settings file of Claude Code**: choice, program, model, effort, pause limit, call cap, size limit, proof run, count of started calls, consents by song, log. One file for all programs of the person.
- **Change**: what the person did in one step (one or more touched settings, a consent, a withdrawal, a turning on or off, a counted call).
- **Usage hold**: the stored word of this login that further sends could cost money.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a withdrawal, a turning off or a lowered limit in one window, 0 programs are started by the other window against it.
- **SC-002**: In 50 of 50 rounds with one call left exactly 1 program starts.
- **SC-003**: After any order of changes in two windows no value is lost that only one of them had changed.
- **SC-004**: A hold that is stored during the program check stops 1 of 1 sends.
- **SC-005**: Each planted fault of the table turns its test red and no other.

## Assumptions

- All programs of one person on one computer share this file. Programs on two computers with a shared folder are not considered.
- The file is small; reading it for each preview and each start is not noticed.
- The file of the proof runs is a list that is only added to; it is safe already, and its last look now happens in the same step as the count.

## Out of scope and neighbours

- **MG-4354** makes changed limits reach a running connection with an API key. Claude Code's limits belong to this feature; neither builds the other's.
- **MG-4316**, **MG-4307** and **MG-4409** don't touch this file.
- **MG-4439** reads the usage when the preview opens; the order of that reading and the consent question stays.
- **For the lead**: a batch (`src/qt/factory_cli_route.cpp`) reads the usage before each song and then checks the program, so it has the gap of row 6 for one song. A hold found there must end the batch as a pause; that is a change of its own.
- **Public page**: `docs/guides/ai-composer.md`, "Two windows or programs", gets one sentence that names the Claude Code settings.
- The specifications of MG-4108 and MG-4198 are not edited; the usage state of a login has its own file and its own lock.
