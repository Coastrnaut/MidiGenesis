# Feature Specification: Answers and consent follow a song from "New song with AI"

**Feature Branch**: `spec/next-answers` (specification only; the build gets its own branch)

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4440: "They are stored under the temporary song's id, so the saved song asks again. Read, not reproduced." AC-1: "after saving, the song's answers are listed in it and
consent is not asked twice for the same song [planted: the temporary id]".

## Background

With no song open, **Create** opens the window **New song with AI**. The song is only in memory there until the person presses Apply; then it is saved in a folder of its own and opened.

The studio files two things per song, outside the song: the person's consent to use Claude Code or the Claude API for it, and, in the application data folder, the records of the calls. For Claude Code each
answer is stored there too, as readable text.

Today (read, not reproduced):

- The window makes a temporary song with an ID of its own (`src/gui/ai_new_song_window.cpp:42`). Every request names that ID (`src/gui/ai_verb_panel.cpp:628`, `src/gui/brief_editor.cpp:699-707`), and with it go
  the consent (`src/qt/cli_studio_route.cpp:429`, `src/ai/api_verb_route.cpp:183`) and the folder of answers and records (`src/gui/cli_verb_transport.cpp:36-41`, `src/ai/api_verb_route.cpp:169`).
- Apply saves the song under a new ID (`src/gui/document.cpp:1169`). Nothing remembers the first one.
- So the first request in the saved song asks for the consent again, for the song in which it was just given.
- The answers that the song was made from lie in a folder whose name leads to no song. The person paid for them and can't find them from the song.
- No window lists the stored answers of a song at all. A path is shown only right after a send.

## Words

- **New-song window**: the window New song with AI.
- **Song's ID**: the number by which the studio files consent, records and stored answers. The person never sees it.
- **Stored answer**: an answer of Claude Code as a text file in the application data folder. Answers of the Claude API aren't stored there (privacy guide).

## How it stands on main (2026-12-31)

Main links the requests and answers of the window to the stored song by a note (MG-5284, MG-5354), and MG-4903 lists the kept answers of Claude Code. Only the consent was missing. It is built as amendments/001.md says; that amendment replaces "one ID" (FR-001, FR-004, FR-005 and tasks T003 to T007) and says which task is delivered where.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default (lead's standing rule); all are reversible.

- Q: Do consent and answers go to the saved song by moving them, by a link, or by keeping one ID? → A: By keeping one ID. Nothing is moved, so nothing can be lost on the way, and no second record can disagree.
- Q: Is it right that a consent given before the song existed counts for it afterwards? → A: Yes. The person was asked for "this project", and it is the same song. Every condition of the consent is checked at each send, as always.
- Q: Does a second song from the same window take the consent along? → A: No. It is another song, and it asks.
- Q: Which answers does the list hold, only the one that became the song? → A: All that came for this song, used or not. The unused ones were paid for as well.
- Q: Does the list show answers of the Claude API? → A: No, because no file of them exists. The list says so, so that nobody searches for them.

### Session 2026-12-26

Decided by the lead, with today's sentences; nothing was asked.

- Q: When may the notice of a private part (Edit > Private parts) say "No earlier send of this song is recorded."? → A: Only when it is known: every place where the studio records a request of this song was read, and all its requests were
  filed under its ID. Otherwise it says "The record of earlier sends can't be read."
- Q: Which records count? → A: Those in the song's folder, and the studio's own ones for the tab AI verbs, for Claude Code and for the Claude API. They have the song's ID since FR-001.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One consent for one song (Priority: P1)

A person describes a song, allows Claude Code for it, and applies the AI's song. In the saved song they ask for a change. They see the text and their usage before the send, as always. The question "Allow Claude
Code (subscription)?" doesn't come again.

**Why this priority**: The person answered for this song a minute ago. A question that comes twice teaches people to click it away.

**Independent Test**: Create, allow, and apply in the new-song window with a stand-in; prepare and send a change in the saved song; count the questions.

**Acceptance Scenarios**:

1. **Given** a song that was made in the new-song window with a consent for Claude Code, **When** the person sends the next request in the saved song, **Then** the consent isn't asked again, and
   preview, usage and guard are the same as always.
2. **Given** the same with the Claude API, **Then** the same.
3. **Given** that the program version, the model, the key, the cost limit, or the text of the consent has changed in the meantime, or that the person has withdrawn their consents, **Then** the question
   comes, as in every song.
4. **Given** another new song, **When** the person sends its first request, **Then** the question comes. A consent never goes from one song to another.

---

### User Story 2 - The song knows its answers (Priority: P1)

The person made three attempts in the new-song window and applied the third. In the saved song they open **Stored answers of this song** and find all three, with the time, the action and the model.

**Why this priority**: They're paid for, and the second half of the acceptance. Today a person must search folders with unreadable names.

**Independent Test**: Three answers of a stand-in in the new-song window, Apply the third, open the list in the saved song, compare the texts.

**Acceptance Scenarios**:

1. **Given** answers that came in the new-song window before Apply, used or not, **When** the person opens the list in the saved song, **Then** each is listed once, newest first, with its time, action
   and model, and can be read.
2. **Given** an answer that comes in the saved song later, **Then** it is in the same list.
3. **Given** a song without a stored answer, **Then** the list says so, and says where answers of the Claude API are (only in the window, until they're saved as a file).
4. **Given** a file or a record that can't be read, **Then** the others are listed, and the damaged one is named, not hidden.
5. **Given** that the list is opened, **Then** nothing is sent, changed or stored.

---

### User Story 3 - What isn't saved stays as it is today (Priority: P2)

The person closes the new-song window without a song. The stored answers stay in the application data folder, as the consent text and the privacy guide say. They belong to no song.

**Why this priority**: The promise about where answers are must stay true.

**Independent Test**: One answer, close with discard, then a second new song: its list doesn't hold that answer, and its consent is asked.

**Acceptance Scenarios**:

1. **Given** a window that was closed without a song, **When** the person makes another new song, **Then** neither the consent nor the answers of the first go to it, and the first one's files are still there.
2. **Given** that saving fails (a full disk), **When** the person presses Apply again and it works, **Then** consent and answers are with the saved song.

### Edge Cases

- The song was saved but couldn't be opened (MG-4349): consent and answers are with it when the person opens it later.
- The window stays open after the save, because another answer waits in it, and the person makes a second song from that one: it gets an ID of its own, and is asked for its consent. Answers that came before the first save stay
  listed with the first song. The window's message says so.
- A failed save can leave a folder with an empty song (as today). It has the same ID as the song that is saved afterwards, like a folder that somebody copied. Nothing is lost by it.
- Songs saved before this feature: their first answers can't be matched, because nothing links them. They stay where they are, and the song asks once, as today.
- The song's folder was copied by the person: both have the same ID, consent and list, as today.
- Two studio programs with a new-song window each: two IDs.
- Earlier sends of a song aren't known when: the song isn't in a song folder; an AI wrote notes of it and no request is recorded (its first requests have another ID); it was imported from an archive; a record is damaged; or the command
  line asks, which doesn't know the studio's data folder. A song that an AI wrote, whose notes a person then replaced by another file's, is not told apart from a song without an AI (known limit).
- Offline songs made in that window, or a song with no request: there is nothing to follow, and the list is empty.
- A long list: it is read when the person opens it, not at the start of the studio.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song that is saved from the new-song window MUST have the ID under which this window filed its consent, records and answers.
- **FR-002**: A consent that was given in the new-song window MUST count for the saved song, for Claude Code and for the Claude API, under exactly the conditions that hold in every song. Its text and its question stay as they are.
- **FR-003**: A consent MUST NOT count for any other song.
- **FR-004**: One ID MUST be used for one saved song only. After the first song was saved, the window MUST file under a new ID, and a second song from it gets that one.
- **FR-005**: When the save fails, the ID MUST stay with the window for the next try.
- **FR-006**: No stored answer and no record may be moved, copied, renamed or deleted by this feature.
- **FR-007**: The tab **AI verbs** of a saved song MUST offer **Stored answers of this song**: every stored answer of this song, newest first, with time, action and model, and its text on request. A button MUST open the folder.
- **FR-008**: An answer whose record is missing, and a record whose file is missing, MUST be listed with what is known of them. A damaged record MUST be named by its place in the file.
- **FR-009**: The list MUST be read only when the person opens it. Reading it MUST NOT send, change or store anything.
- **FR-010**: With no stored answer the list MUST say so, and MUST say that answers of the Claude API are only in the window until the person saves them as a file.
- **FR-011**: The list MUST be usable with the keyboard and named for screen readers.
- **FR-012**: The usage guard, the preview, the question about an imported song, and the call counters MUST stay as they are.
- **FR-013**: The privacy guide MUST say that the stored answers of the open song are listed in the tab AI verbs, and that an unsaved new song's answers stay in the application data folder.
- **FR-014**: The notice of a private part MUST name the recorded requests of this song that the studio filed in its own data folder, as it names those in the song's folder; stand-ins and refused requests don't count, and one request
  counts once. It MUST say "No earlier send of this song is recorded." only when that is known (Session 2026-12-26).

### Which test shows each requirement as broken

| Requirement | Test on the person's way | Planted fault that turns exactly it red |
|---|---|---|
| FR-001, FR-002 | `backlog.mg_4440.ac01_consent_once_cli`: Create, allow, Apply; a change in the saved song; one question in all | The saved song gets an ID of its own (today's code) |
| FR-002 | `backlog.mg_4440.ac01_consent_once_api`: the same with the Claude API | The ID goes on for Claude Code only |
| FR-002 | `backlog.mg_4440.ac01_consent_conditions`: another model, then consents withdrawn; asked both times | The saved song counts as allowed without the check |
| FR-003, FR-004 | `backlog.mg_4440.ac01_second_song_asks`: a first song that is saved but not opened, a second from the same window; it asks, and the IDs differ | The ID isn't used up |
| FR-003 | `backlog.mg_4440.ac01_closed_window`: close without a song, new song; it asks, its list is empty, the old files are there | One ID for all new-song windows |
| FR-005 | `backlog.mg_4440.ac01_failed_save`: the first save fails, the second works; no second question | The ID is used up by the failed try |
| FR-006 | `backlog.mg_4440.ac01_files_stay`: names and bytes below the data folder are the same before and after Apply | The folder is renamed at Apply |
| FR-007 | `backlog.mg_4440.ac01_answers_listed`: three answers before Apply and one after it; four rows, the texts equal | Only answers since the save are listed |
| FR-008 | `backlog.mg_4440.ac01_damaged_row`: one broken line, one missing file, one file without a record | The list ends at the broken line |
| FR-009, FR-012 | `backlog.mg_4440.ac01_list_reads_only`: opening the list starts no program, counts no call, changes no file | The list asks for the usage |
| FR-010 | `backlog.mg_4440.ac01_empty_list`: the sentence is there | An empty list without a word |
| FR-011 | `backlog.mg_4440.ac01_keyboard`: open the list, choose a row and read it by keys; each part has a name | The list can't take the focus |
| FR-013 | `backlog.mg_4440.ac01_pages`: both guide pages name the list and the place of an unsaved new song's answers | The sentence is missing |
| FR-014 | `private.window.sent_from_ai_verbs`: a request of each AI in the studio's data folder is named, once; a damaged record is said | Only the song's folder is read; damage counts as "none" |
| FR-014 | `private.window.sends_not_known`: no folder, an AI's song without a record, an imported song, a studio part that doesn't know the data folder; and `private.cli.person` for the command | Each of the four, and the command, says "none" |

### Key Entities

- **Song's ID**: made with the new-song window, passed on once to the saved song.
- **Stored answer**: time, action (Create, Section edit, Global change, Ask; the brief is a Create in the record), model, whether it was a whole answer, file. From the call record and the file, both unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From the first request of a new song to any number of later ones, the consent for one AI is asked once, as long as its conditions are the same.
- **SC-002**: 100% of the stored answers that a saved song was made from can be read from that song, in at most three actions.
- **SC-003**: No consent counts for a second song in any of the tested ways.
- **SC-004**: Not one file below the application data folder differs before and after Apply because of this feature.
- **SC-005**: In none of the five tested cases in which earlier sends aren't known does the notice say that there were none.

## Assumptions

- "Once per song" is what the consent's text says: "for this project". No sentence of the owner changes.
- The answers stay in the application data folder and don't go into the song. That is what the consent text says, and a song that is given away would otherwise carry them.
- **Neighbors**: MG-4373 (a stored answer never replaces another one) gives the file names, for example `call-1-2.txt`; the list takes the name from the record. MG-4260 and MG-3939 own the answer box and the question before a paid answer is
  lost. MG-4441 owns the questions at closing, also for a session without a song folder. MG-4447 owns Write in a song from an AI chart. MG-4398 and MG-4374 own the consent text. MG-4349 owns "saved but not opened".
- Song batches, and AI Regenerate, Vary and Revise file in the song or in the batch's folder. They aren't part of this.
- **Public page**: `docs/guides/privacy-security.md` ("Where copies are kept" and "Claude Code (subscription)") and `docs/guides/ai-composer.md` ("The answer in the AI panel"). Both change.
- The list is new; the ledger's AC-1 asks for it ("the song's answers are listed in it"). The lead decided on 2026-12-23 that it stays in this feature.
