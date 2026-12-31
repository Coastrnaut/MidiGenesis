# Feature Specification: Earlier sends from every place

**Feature Branch**: `feat/mg-5354-earlier-sends-everywhere`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5354: "The list of earlier sends before a song is made private reads every place where a send of this song is recorded, and when a place can't be read it says so instead of 'no earlier send'." Found by the outside reader of MG-5228.

## Clarifications

### Session 2026-12-29

- Q: Where is a send of a song recorded today? → A: In four places. (1) The song's own record: the exchanges, and the booked requests, which are there even when the exchange was cut off. (2) The Claude Code
  calls in the song folder. (3) The Claude Code calls that the studio keeps for this song in its own data folder; the AI panel writes there. (4) The Claude API calls that the studio keeps for this song in the same
  data folder. Only 1 (the exchanges) and 2 were read.
- Q: What about a call that was cut off? → A: It may have been sent, so it is listed, with these words. This holds for a Claude Code call with a start and no end, a Claude API call without an end, and a
  booked request that was given to the network and has no exchange.
- Q: A song that was made in the New song window has a new number once it is stored. Do its first calls count? → A: Yes. The Claude API records already name the stored song (MG-5284). The Claude Code
  records now get one line that names it, written when the song is being stored.
- Q: What does the notice say when a place can't be read? → A: Which record can't be read, and that sends may be missing. The sends of the other places stay in the list. "No earlier send of this song is
  recorded." appears only when every place was read whole and is empty.
- Q: A song without a song folder? → A: Nothing keeps its sends under its name, so the notice says that they aren't recorded for this song. It doesn't say that there was none.
- Q: Which records are not read, because they name no song? → A: The list of provider calls beside the library, the cost record of Compose for songs without a folder, and the runs of the song
  factory. The reports say so; the notice speaks of what is recorded for this song.
- Q: And the command line? → A: `studio private add` shows the same notice and reads the same places, with the studio's usual data folder, or the one of the settings file that
  MIDIGENESIS_STUDIO_SETTINGS names. A studio that was started with `--profile` keeps its data elsewhere, and the command can't know where; its notice and its page say so, and it never says that no send is
  recorded.

### Session 2026-12-29, after the outside reading

- Q: Two songs can be stored from one New song window. Whose are its calls? → A: Both songs': each came from what was asked there. Every stored song is noted; the later one doesn't replace the earlier one. Who is offered an
  unused answer doesn't change: only the song that was stored last (MG-5284).
- Q: And when noting it fails? → A: The song is stored all the same, and the window stays open and says that the list of earlier sends may leave these requests out.
- Q: What if requests are gone from a record of the Claude API, but the cost record or a closing line still shows them? → A: The record counts as one that can't be read, also when the person made an empty file so that the song
  can send again.
- Q: And a Claude API request that never left the computer? → A: It isn't listed when the cost record has it as not sent. Without that record it can't be told and is listed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the sends of the AI panel before marking a part private (Priority: P1)

A person asks the AI panel to change a song. Later they open "Private parts" to keep a part from the AI. The notice there lists the earlier send, with time and AI.

**Why this priority**: today the notice can say that no send is recorded after a send. A person relies on it to judge what has already left the computer.

**Independent Test**: send through the panel with a stand-in, then open "Private parts" on the same song.

**Acceptance Scenarios**:

1. **Given** a song and a finished Claude Code call of the AI panel, **When** the person opens "Private parts", **Then** the notice lists it with its time and model.
2. **Given** a song and a finished Claude API call of the AI panel, **When** the person opens "Private parts", **Then** the notice lists it with its time and model.
3. **Given** a song that was made in the New song window with either of them and then stored, **When** the person opens "Private parts" on the stored song, **Then** the calls made there are listed.
4. **Given** a call of another song, **When** the person opens "Private parts", **Then** that call is not listed.
5. **Given** any of these songs, **When** a person marks it with `studio private add`, **Then** the same notice is shown, and it adds that the records of a studio started with `--profile` weren't read.
6. **Given** a New song window from which two songs were stored, **When** the person opens "Private parts" on either, **Then** the calls of that window are listed.

---

### User Story 2 - A gap in the records is said (Priority: P1)

One of the records is damaged, locked or gone, or a call was cut off. The notice says what it can't tell.

**Why this priority**: "no earlier send" over a record that couldn't be read is a false promise about privacy.

**Independent Test**: put a folder or a damaged line in the place of each record in turn and open "Private parts".

**Acceptance Scenarios**:

1. **Given** one record can't be read and another holds a send, **When** the notice is shown, **Then** it lists that send and names the record that can't be read.
2. **Given** a record that can't be read and no other send, **When** the notice is shown, **Then** it doesn't say that no send is recorded.
3. **Given** a call that was started and has no recorded end, **When** the notice is shown, **Then** the call is listed as one that may have been sent.
4. **Given** a song without a song folder, **When** the notice is shown, **Then** it says that sends of this song aren't recorded.

### Edge Cases

- A record of calls that is gone while the cost record beside it shows requests: it counts as a record that can't be read.
- A record of Claude API calls that is empty, or an older copy, while the cost record shows more requests: the same.
- The note that a song was stored from a window can't be written: the window says it; the song is stored.
- An answer of the other AI that wasn't used: it stays with the stored song and is offered there, once. When that song is deleted, nobody offers it; its file stays.
- The studio's data folder doesn't exist: nothing was recorded there; it is empty, not unreadable.
- Lines written by a newer version count as lines that can't be read.
- A call that is running just now is listed as one that may have been sent.
- A call that was refused before it left is not listed. Neither are stand-ins.
- A send that is in two records of the song (booked request and exchange) is listed once.
- A copy of a song has its own number; sends of the original are listed with the original only. Sends from another computer are not known here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The notice MUST be built from all four places named in the Clarifications, in the studio and on the command line.
- **FR-002**: A call without a recorded end MUST be listed, marked as one that may have been sent.
- **FR-003**: Calls made in the New song window MUST be listed with every song that was stored from that window by this version or a later one. When that can't be noted, the window MUST say so.
- **FR-004**: A place that can't be read, or whose location isn't known, MUST be named in the notice, and MUST NOT hide the sends of the other places. On the command line this includes the studios with `--profile`.
- **FR-005**: "No earlier send of this song is recorded." MUST appear only when every place was read whole and none holds a send. A record from which requests are gone, as its costs or closing lines
  show, was not read whole.
- **FR-006**: For a song without a song folder the notice MUST say that its sends aren't recorded for the song.
- **FR-007**: Refused requests, requests that the records have as never sent, and stand-ins MUST NOT be listed, and no send twice. A request that the provider refused did leave and is listed.
- **FR-008**: Reading MUST change nothing, send nothing and keep nothing open. The only new records name a stored song by its number: one line in the start record of Claude Code, and one line in a list beside the Claude API record. They hold no text, title or path.

### Key Entities

- **Earlier send**: time, AI and model, and whether its end is recorded.
- **Record that can't be read**: its name in the notice; a count of damaged lines where single lines are damaged.

## Success Criteria *(mandatory)*

- **SC-001**: After a send by each of the two AIs of the panel, the notice lists it in 100% of the test cases, also after the song was made in the New song window (by this version or a later one), and for each of two songs from one window.
- **SC-002**: With each of the places made unreadable in turn, the notice never says that no send is recorded, and names the record.
- **SC-003**: The sends of the readable places stay in the list in each of these cases.
- **SC-004**: The notice for a song without any send, with all places readable, is unchanged word for word.

## Assumptions

- The branch stands on MG-5228, whose start record makes a cut-off Claude Code call visible. Without it, FR-002 can't hold for Claude Code.
- Songs that were made in the New song window before this version: their Claude Code calls, and Claude API calls from before MG-5284, carry no link to the song. The notice of such a song doesn't list them and can still say
  "No earlier send of this song is recorded." This is told to the owner; guessing from the AI model that a version names is not part of this feature.
- A song that had no song folder when it was sent, and got one later, has no link to those calls either. The same holds in the studio for a song that was sent from a studio with `--profile`.
- The privacy guide's text is not changed here; the new line in the start record is told to the lead, because the guide's row for that file waits for the owner (MG-5228).
- The new sentences are drafts until the owner has seen them.
