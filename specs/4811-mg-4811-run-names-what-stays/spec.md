# Feature Specification: A script run says what stays

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4811: "`studio run` never says that the song was not changed when it was. A failed transcript write names the new version, says that only the transcript is missing and that the script must not be run again. A refused line says how many lines were kept and that repeating the script applies them again. The transcript's place, including a file to be replaced, is checked before the first line."

## Clarifications

### Session 2026-12-25

Autonomous run: these are the author's defaults, not answers of the owner; each can be changed later.

- Q: Which error wins when a line was refused and the transcript could not be written either? → A: The transcript's error code and exit code, as today; its message also holds the whole text of the refused line.
- Q: What counts as a line that was kept? → A: A line after which a branch of the song has another newest version than before it. A line that only reads isn't counted.
- Q: May the check before the first line refuse a file that could still be written? → A: It refuses only what at that moment is a folder, is marked read-only (Windows) or is held open by another program without permission to replace it (Windows). A short lock is tried again for as long as the real write would.
- Q: What does a run on a copy (`--input`, or a dry run) say? → A: That it worked on a copy, never that the song was changed.

### Session 2026-12-26

After the outside judge's reading; again the author's defaults.

- Q: What does a run on a copy say about the draft of `--atomic`? → A: That nothing was kept. The copy is thrown away at the end, and the draft with it.
- Q: Another program saves the song between two lines; is that a line that was kept? → A: No. Only a version that is new after a line, compared with the moment right before that line, counts.
- Q: Can a line change the target branch in spite of `--atomic`? → A: Yes, accepting a stored proposal always writes to `main`. Such a line is counted and named, also with `--atomic`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A missing transcript doesn't lead to doubled edits (Priority: P1)

Someone runs a script of edits. The edits are stored, and then the transcript can't be written. Today the answer ends with "the song was not changed", so they run the script again and every edit is applied twice (reproduced, 85 runs, R283).

**Why this priority**: the sentence is false and leads directly to a damaged song.

**Independent Test**: let the write fail after the lines ran and read the answer.

**Acceptance Scenarios**:

1. **Given** a script whose lines changed `main`, **When** the transcript can't be written, **Then** the answer names the newest version of `main`, says that only the transcript is missing and says not to run the script again.
2. **Given** the same with `--atomic`, **When** the commit succeeded, **Then** the answer says the same with the committed version.
3. **Given** `--atomic` and a run that committed nothing, **When** the transcript can't be written, **Then** the answer says that the script didn't change `main` and names the draft.
4. **Given** a script that only reads, **When** the transcript can't be written, **Then** the answer says that no line changed the song.

---

### User Story 2 - A refused line says what the lines before it did (Priority: P1)

Someone runs a script without `--atomic`; line 4 is refused. Lines 2 and 3 stay in the song. Today only the error of line 4 is shown, so correcting line 4 and repeating the script applies lines 2 and 3 again.

**Why this priority**: the same damage by a more frequent way.

**Independent Test**: plant a refused fourth line and read the answer.

**Acceptance Scenarios**:

1. **Given** two lines that changed the song, **When** the next one is refused, **Then** the answer says that 2 lines were kept, names the newest version and says that repeating the script applies them again.
2. **Given** `--atomic`, **When** a line is refused, **Then** the answer says that the script didn't change `main` and names the draft that was kept.
3. **Given** no line changed the song, **When** a line is refused, **Then** nothing about kept lines is said.
4. **Given** a run on a copy (`--dry-run` or `--input`), with or without `--atomic`, **When** a line is refused after others changed the copy, **Then** the answer says that the script ran on a copy and that nothing was kept, and it names no draft.
5. **Given** `--atomic` and another program that saves on `main` between two lines, **When** a later line is refused, **Then** the answer says that the script didn't change `main` and names the draft.
6. **Given** `--atomic` and another program that saves on `main` before the commit, **When** the commit is refused, **Then** the answer says that nothing was committed, that the script didn't change `main`, and names the draft.

---

### User Story 3 - A transcript that can't be written is found before the first line (Priority: P2)

Someone passes `--overwrite` for a transcript that is a folder, is read-only or is open elsewhere. Today the lines run first.

**Why this priority**: it prevents most cases of story 1.

**Independent Test**: each of the three places; no line has run.

**Acceptance Scenarios**:

1. **Given** a folder with the transcript's name, **When** the script is run with `--overwrite`, **Then** it's refused, no line ran and the folder is as before.
2. **Given** a read-only file or a file held open elsewhere (Windows), **When** the script is run with `--overwrite`, **Then** the same.
3. **Given** a normal existing file, **When** the script is run with `--overwrite`, **Then** the check leaves it unchanged and the run replaces it at the end.

### Edge Cases

- The place is good before the first line and bad afterwards (disk full, file opened meanwhile): story 1 applies.
- Lines work on several branches: each branch with a new version is named.
- `--continue-on-error`: every changing line counts, also those after the refused one.
- A refused line that itself changed the song counts.
- The versions can't be read: no number of kept lines is claimed; the answer says to look at the song before the script is run again.
- A run on a copy: the answer says so, says that nothing was kept, names no draft and never warns about repeating.
- Another program saves on a branch that a line of the script changed: the version that is named is the newest one after the last line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: No answer of `studio run` may say that the song wasn't changed after a line or a commit of this run changed it.
- **FR-002**: When the transcript can't be written after changing lines, the answer MUST name each changed branch with its newest version, say that only the transcript is missing, name its file and cause, and say not to run the script again.
- **FR-003**: When a line is refused without `--atomic`, the answer MUST give the number of lines that changed the song, the changed branches with their newest versions, and say that repeating the script applies them again. It MUST say nothing of this when no line changed the song.
- **FR-004**: With `--atomic` and nothing committed, the answers to a refused line, a refused commit and a missing transcript MUST name the draft, and MUST say that the script didn't change the target branch unless one of its lines did.
- **FR-005**: The answer of a failed transcript write MUST carry the run's result (outcome, counts, draft, commit), with the transcript marked as not written.
- **FR-006**: Before the first line the transcript's place MUST be tried: a file can be made in its folder, and an existing file of that name can be replaced. Trying MUST leave an existing file unchanged and leave no file behind.
- **FR-007**: The general message of a failed output file MUST name the file and MUST NOT speak about the song.
- **FR-008**: Error codes, exit codes and the transcript's format stay as they are.
- **FR-009**: On a copy, with `--atomic` or after a line that changed the copy, every answer after a refusal MUST say that nothing was kept. No answer on a copy may name a draft as kept.
- **FR-010**: A version that another program saves between two lines MUST NOT be counted as a line of the script.

### Key Entities

- **Kept line**: a script line after which a branch other than the draft has another newest version than right before it.
- **Transcript**: the output file with one record per line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested failures the answer's statement about the song agrees with the song's versions.
- **SC-002**: In the three `--overwrite` cases 0 lines run (Windows; the folder case everywhere).
- **SC-003**: With each planted fault at least one test turns red.

## Assumptions

- The sentences are defaults for the owner; they're listed in contracts/texts.md.
- The number of changed lines is found by comparing the newest versions right before and right after each line. A save by another program while a line is running can't be told apart from that line and is counted; between lines it isn't.
- `song create --out` and `chart calibrate` get their own sentences in MG-4834.
- Undoing the kept lines automatically is out of scope; `--atomic` exists for that.
