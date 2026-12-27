# Feature Specification: The person's list of artist and song names is used for every AI plan

**Feature Branch**: `fix/name-list`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4149 (from the re-check of MG-1977): the program can compare an AI plan with a private list of artist, band and song names, but nobody can give it that list. Nothing outside a test hands it over. A plan whose title names a listed artist is accepted in the studio window and on the command line.

## What the program does today

- Every plan that an AI writes is checked before it is accepted. The check refuses six phrases such as "in the style of".
- The same check can refuse names from a list. No file, setting or option gives it one, so names are never refused.
- The field in which a person repairs a refused plan checks without a list, too.

## Clarifications

### Session 2026-12-22

Nobody could be asked; the recommended answers were taken. They can be changed later.

- Q: Which file counts when there are several places? → A: The file beside the settings file, when the studio was started with its own settings file; else the file named in the environment (`MIDIGENESIS_NAME_LIST`); else `name-list.txt` in the settings folder of MidiGenesis. Only one file is used. This is the order in which the stored consents are found.
- Q: Is a missing file that the environment names an error? → A: Yes. The person named it on purpose, so the program says that it cannot be read. Only the usual place may be empty.
- Q: How does somebody run the program without the list that lies at the usual place? → A: The environment setting gets the value `none`. All tests of the project use it, so that a list on the computer of a tester changes no result.
- Q: Does an unreadable list stop work without an AI? → A: No. It stops a question to an AI and the check of a repair, nothing else.
- Q: Is a plan checked again that was accepted before the name was put on the list? → A: No. The list counts for answers and repairs that arrive while it is there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan with a listed name is refused (Priority: P1)

A musician keeps a private text file with names that must not appear in new songs, one name per line. When an AI answers with a plan that holds one of these names, the plan is refused. The AI is asked once more, as for every other refusal, and a second plan with the name is not accepted either.

**Why this priority**: the project allows no imitation of artists. Without the list, half of the check does nothing.

**Independent Test**: put an invented name into the list, let a scripted AI answer with that name in the title, and see the refusal in the window and on the command line.

**Acceptance Scenarios**:

1. **Given** a list with an invented name, **When** an AI answers in the studio window with a plan that has this name in its title, **Then** the plan is refused with `plan.artist_reference` and its line, and no plan is offered for approval (AC-1). Planted: the list is not handed over; the same plan is accepted and the check fails.
2. **Given** the same list, **When** the same answer comes through `studio song create`, **Then** the command ends with the refusal, names the reason and stores no accepted plan (AC-1). Planted: as in scenario 1.
3. **Given** a first answer with the name and a second one without it, **When** both arrive, **Then** the second plan is accepted.
4. **Given** no list file, **When** an AI answers, **Then** everything is as before this change.

---

### User Story 2 - The repair field gives the same reason (Priority: P1)

A musician opens a refused plan and edits it. If a listed name is still in it, the field says so with the same reason as before.

**Why this priority**: otherwise the person could save by hand what was just refused, without a word.

**Independent Test**: refuse a plan by its name, check the unchanged text in the repair field, then remove the name and check again.

**Acceptance Scenarios**:

1. **Given** a plan refused for a listed name, **When** the person checks the text again with the name still in it, **Then** the field shows `plan.artist_reference` with the line and the plan stays refused (AC-2). Planted: the field checks without the list; the text is accepted and the check fails.
2. **Given** the same text without the name, **When** the person checks it, **Then** the plan is accepted.

---

### User Story 3 - A list that cannot be read is said before anything is sent (Priority: P1)

A musician has a list, but the program cannot read it: it is a folder, it is far too large, or it was saved in a form that is not plain text. The program says so and asks no AI.

**Why this priority**: a list that is silently treated as empty gives false safety, and a paid request could be wasted.

**Independent Test**: put a file that is not plain text at the place of the list and ask for a plan.

**Acceptance Scenarios**:

1. **Given** a list that cannot be read, **When** the person asks an AI for a plan in the window, **Then** the window names the file and the cause, and 0 requests are made (AC-3). Planted: the list counts as empty; the request is sent and the check fails.
2. **Given** the same list, **When** `studio song create` is about to ask an AI, **Then** it ends with an error that names the file and the cause, and 0 requests are made (AC-3). The brief stays saved in its draft, as after a missing consent; `--resume` goes on from there.
3. **Given** the same list, **When** the person checks a repaired plan, **Then** nothing is saved and the cause is shown.
4. **Given** the same list, **When** a plan is made without an AI, **Then** it is made as before.
5. **Given** the same list, **When** `studio song create` runs as a dry run, or with the wish to go on without an AI if the AI fails, **Then** it ends with the same error. The offline planner doesn't step in, because it would hide the cause.

---

### User Story 4 - The list stays private (Priority: P1)

The list says something about its owner. It stays in its file.

**Why this priority**: songs are shared, exported and partly sent to an AI provider.

**Independent Test**: use a list with several invented names, get one of them refused, and look for the other names in everything that was stored, exported, logged or sent.

**Acceptance Scenarios**:

1. **Given** a list with three names and an answer that holds one of them, **When** the plan was refused, repaired and stored, **Then** the two other names appear in no stored record of the song, no exported file, no log and no request (AC-4). Planted: a reason that quotes the list; the check fails.
2. **Given** a list, **When** the program reports that it is in use, **Then** it tells the number of names, never a name.

### Edge Cases

- The file is empty or holds only remarks: it is a list with 0 names, and the program says 0.
- The file starts with the mark that some Windows editors put before plain text: the first name still counts.
- The environment names a file that is not there: this is said like any other list that cannot be read.
- A plan was accepted before a name was put on the list: it stays accepted.
- The file was changed while the program runs: the next question to an AI, and the next check of a repair, uses the new content.
- A listed short name inside a longer word: no refusal, also when the letter next to it has an accent.
- A listed name next to curly quotation marks or a long dash: refused.
- A listed name of two words is the name of a section, `Zorblax_Quintet`: refused.
- A listed name directly next to a Chinese or Japanese character, without a blank: refused.
- The name that is refused stands in the plan itself. The reason quotes the plan's own words, as before; that text is stored with the refused plan and returned to the AI that wrote it.
- No AI is set up in the window: the window offers to go on without an AI, as before, and doesn't look at the list.
- `studio song create` goes on with a song whose plan is already stored: no AI is asked, so the list isn't read.
- Long plans that are made in several steps: the finished plan is checked with the list as well.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to give the program a list by putting one plain text file at one documented place: `name-list.txt` in the folder of the program's settings. The environment setting `MIDIGENESIS_NAME_LIST` MUST be able to name another file, or to say `none` for no list. The order of the places is that of the Clarifications.
- **FR-002**: The studio window and `studio song create` MUST read the list each time just before they ask an AI for a plan, and use it for the first answer and for the answer to the repair request.
- **FR-003**: A plan that holds a listed name MUST be refused with `plan.artist_reference` and its line, and MUST NOT be offered for approval.
- **FR-004**: The repair field MUST check with the current list and show the same reason.
- **FR-005**: A file that exists and cannot be read as plain text (not a file, larger than 256 KiB, no permission, or not plain UTF-8 text) MUST be reported with its path and the cause before a request is recorded or sent. It MUST NOT count as an empty list. The same holds for a file that the environment names and that is missing. Without a file at the usual place there is no list and no message.
- **FR-006**: The list MUST NOT be written to a song, an export, a log, a result or a request. Only the number of names may be told.
- **FR-007**: While a list is in use, the window and the result of `studio song create` MUST tell how many names are checked.
- **FR-008**: A Latin letter outside plain English (with an accent, also one stored as a character of its own, or a letter such as ß, æ or ø), a Greek letter or a Cyrillic letter next to a match MUST count as a letter, so that a short name isn't found inside a longer word. Punctuation outside plain English MUST NOT. A letter of a script that puts no blanks between words (Chinese, Japanese and others) MUST NOT either, so that a listed name directly next to it is still found. Plain English letters and digits count as part of the word, as before. Every other character ends a word, also a letter of another script that puts blanks between words, such as Hebrew, Arabic or Korean.
- **FR-012**: A listed name MUST also be found when the plan writes a no-break space or an underline (`Zorblax_Quintet`) where the list has a blank, or a curly apostrophe where the list has a straight one, and the other way round. The six built-in phrases keep their check.
- **FR-009**: Without a list file, every request, answer, stored record and message MUST be as before.
- **FR-010**: The check of a plan made in several steps MUST be able to use the list.
- **FR-011**: Tests and documents MUST use invented names only.

### Key Entities

- **Name list**: a private plain text file of the person; one name per line; blank lines, lines that start with `#` and names of one character are skipped.
- **Refusal**: the reason with its code, its line and the plan's own words.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the window and on the command line, 100% of the tested plans with a listed name are refused, and the same plans are accepted without a list.
- **SC-002**: In every tested case of a list that cannot be read, 0 requests are recorded or sent.
- **SC-003**: 0 occurrences of the other listed names in the stored song, the exported files, the logs, the results and the requests.
- **SC-004**: All existing tests of plan checks keep their expected answers.
- **SC-005**: Each planted fault of User Stories 1 to 4 is caught by its test.

## Assumptions

- The ledger names the command `studio song write`. No such command exists; the command that asks an AI for a plan is `studio song create`.
- The offline planner writes no names of its own. It stays as it is and needs no list.
- Letter case is compared for plain English letters only, as MG-1977 decided. The person writes a name with an accent in the case in which it may appear.
- Other differences in writing make another text, which is not found: a hyphen or nothing between the words, or an apostrophe left out.
- Plans that a person writes, and music that an assistant writes over the tool server, are not AI plans in the sense of this feature.
- Songs that an AI writes as a whole (the Create sentence in the AI panel, the song factory) aren't plans either, so they aren't checked for
  the names. The guide says so.
- The recorded experiments keep their own check and are not changed.
- MG-1977 supplies the check, MG-624 the repair field.
