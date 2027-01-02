# Feature Specification: "Delete all records" names the records of Claude requests that stay

**Feature Branch**: `feat/mg-5040-delete-names-paid-records`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5040 (PRIVACY, VALUE 6): "Delete all records" for a song also deletes, or names, the records of its paid requests in the `claude-api` folder. First find out what the button's text promises.

## What the button promises today

Tools > Transcripts, **Delete all records...**, says "removes every record and every transcript; keeps music, history, candidates and what was spent". It removes the records inside the song. Two folders in the application data folder stay, and the window doesn't name them:

- `claude-api/projects/<song>`: the person's yes, one record per request and booking, the outcomes. No text of requests or answers.
- `claude-cli/projects/<song>`: one record per call, and **every answer as plain text** in `provider/claude-cli/replies`.

So a person who deletes "all records" can believe that no answer is left on the computer. That is wrong when Claude Code was used.

## How it stands on main (2026-12-31)

Since MG-5231 "Delete all records" also deletes the stored answers of the Claude API for the song. They are therefore not named as something that stays; the Claude API folder is named only when more is in it. The sentence says that the records name the place in the song (branch, bars, tracks), too.

Known limit: requests that were sent in the New song window, before the song had a folder, stand in a folder of their own that is linked to the song (MG-5354). The window does not name that one yet.

## Clarifications

### Session 2026-12-26

Answered by the building agent with the recommended choice, because runs don't stop for reversible questions.

- Q: Are the records outside the song deleted or named? → A: Named. The cost limit and the check for requests with no known end need them.
- Q: Does this cover only the Claude API folder that the task names? → A: No, also the Claude Code folder. The same button leaves it too, and it is the one that holds answers as plain text.
- Q: What does the window say when it can't look into a folder? → A: It names it. "May hold records" is safer than silence.
- Q: Does the button work when only records outside the song exist? → A: No, it stays off, because it would delete nothing. The window still names the folders.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows what stays (Priority: P1)

A person who wants to remove the traces of AI requests of a song opens Tools > Transcripts. The window names the folders outside the song that hold records of its requests, says what is in them and why they stay. The question before deleting says it again, and so does the result.

**Why this priority**: a false "everything is deleted" can lead a person to pass on a computer or a backup that still holds answers.

**Independent Test**: make both folders for a song, open the window, delete all records, and compare the texts and the files.

**Acceptance Scenarios**:

1. **Given** a song with records in the Claude API folder, **When** the window opens, **Then** it names this folder with its full path, says that it holds no text of requests or answers, and says that the cost limit needs it.
2. **Given** a song with records in the Claude Code folder, **When** the window opens, **Then** it names this folder with its full path, says that it holds the answers as plain text, and says that the person can delete its folder `replies`.
3. **Given** one of these folders, **When** the person presses **Delete all records...**, **Then** the question says that these records stay, before the person answers.
4. **Given** the person said yes, **When** the records in the song are deleted, **Then** the result says that the records outside the song are still there, and every file in both folders is unchanged, except the song's title (MG-4776), which goes as today.

### User Story 2 - Nothing is said when nothing stays (Priority: P2)

A person who never sent a request of this song to Claude sees the window, the question and the result as today.

**Why this priority**: a warning about folders that don't exist teaches people not to read it.

**Independent Test**: open the window for a song without these folders and compare the texts with today's.

**Acceptance Scenarios**:

1. **Given** a song without records in either folder, **When** the window opens and the person deletes all records, **Then** all texts are those of today.
2. **Given** another song with such records, **When** the window opens for this song, **Then** the other song's folder isn't named.

### Edge Cases

- The song holds no record, but a folder outside it does: the button stays off, and the window still names the folder.
- A folder can't be looked at (no access rights): it is named, because it may hold records.
- The folder is there but empty, or holds only the song's title: it isn't named.
- The song is open read-only: the folders are named.
- A path with signs that a text can take for formatting is shown as plain text.
- The person deletes the records in the song, and deletes `replies` by hand later: the window then names the folder without the sentence about answers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The window MUST name each folder outside the song that holds records of this song's Claude requests, with its full path, and MUST say that **Delete all records...** doesn't delete it.
- **FR-002**: For the Claude API folder the window MUST say what it holds (the person's yes, time, model and cost of each request; none of the words) and why it stays (the cost limit and the check for requests with no known end need it).
- **FR-003**: For the Claude Code folder the window MUST say what it holds. When it holds kept answers, the window MUST say that they are plain text and that the person can delete the folder `replies` without a change to the song.
- **FR-004**: The question before deleting MUST say that these records stay and where the window names them. Its default answer MUST stay No.
- **FR-005**: The result after deleting MUST say that these records are still there.
- **FR-006**: Without such a folder, the window, the question and the result MUST be word for word those of today.
- **FR-007**: MidiGenesis MUST NOT delete, change or make a file in these folders because of this feature.
- **FR-008**: The texts MUST be shown as plain text, MUST be readable by a screen reader, and the path MUST be selectable, so the person can copy it.
- **FR-009**: The description of the button MUST say that it is about the records in the song. The privacy guide MUST say the same as the window.
- **FR-010**: The texts MUST NOT show a key, the title of a song, or any text of a request or an answer.

### Key Entities

- **Record in the song**: what the button deletes: the records of AI exchanges and the transcripts.
- **Record outside the song**: what stays: the song's folder under `claude-api`, and the song's folder under `claude-cli`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 4 of 4 combinations (no folder, only the first, only the second, both) the window, the question and the result name exactly the folders that hold records.
- **SC-002**: After a confirmed deletion, 100% of the files in both folders have the same bytes as before, except the song's title file.
- **SC-003**: With no folder, 0 words of the window, the question and the result differ from today's, apart from the button's description.

## Assumptions

- Naming is chosen, not deleting. The cost limit adds up the bookings of all songs, and a missing call record of a song with bookings stops its paid sends (MG-4776, FR-016). Deleting these records would raise what can be spent and could hide a request with no known end. This choice is reversible.
- A button that deletes the kept answers of Claude Code is a new action with its own question. It is out of scope here and is reported to the lead.
- Transcript files of the provider studio, the usage log of Claude Code and run folders of song batches don't belong to one song's AI exchanges; the privacy guide names them.
- A song made in **New song with AI** has its Claude Code answers under the id of that window's temporary song (privacy guide). The window can't name that folder, because the song doesn't know that id. The guide says so already.
- MG-4776 is there: it removes the song's title with the records.
