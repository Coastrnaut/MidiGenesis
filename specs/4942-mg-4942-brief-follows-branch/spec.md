# Feature Specification: The Brief panel follows the branch and the song in front (MG-4942)

**Feature Branch**: `feat/mg-4942-brief-follows-branch`

**Created**: 2026-12-25

**Status**: Draft

**Input**: "In a window that can edit, the Brief panel isn't reloaded after a switch of branch, so an edited brief replaces the new branch's brief.
The panel shows the brief of the branch in front, and text that was typed but not stored before the switch isn't lost without a word. Check the
plan panel and the other panels that hold typed text for the same fault."

Each branch of a song keeps its own brief and its own plan text. The plan panel follows a switch of branch (MG-1638); the Brief panel does so only
in a song that is open read-only (MG-4767). Reading the code showed the same fault at a second door: a song opened in a window that runs already.

## How it stands on main (2026-12-31)

The Brief tab follows the branch and the song since c05bb571c2 (tests/gui/test_branch_switch_brief.cpp); US1 and most of US2 came with it. Built here on that code is the rest:

- a text typed before a song was open becomes the song's, or goes into a named file of the song folder when the song has its own (FR-005);
- a text that the song did not take: a switch of branch is refused with the reason and nothing is lost, so no file is written then; at a close it goes into a file, and the person is asked when there is none (FR-006);
- at the end of the Windows session the file is written without a question, a key replaced by [secret] (FR-011);
- an unreadable stored brief is copied before a typed one takes its place (FR-007), and values without a field stay (FR-010).

Not taken: the part about *Edit here* (MG-4767, not on main) and the passage in the user guide, whose words the owner has not read. FR-007 of a key in an unreadable brief is met by MG-5023, which takes the key out when the draft is read. Edit T003, T007, T009, T016 and T021 in that sense; the tests that main's own file has are not repeated.

## Clarifications

### Session 2026-12-25

Answered with the recommended reversible default, without asking the owner.

- Q: What does the panel show on a branch that has no brief? → A: Nothing. A copy would become that branch's brief with the first word typed.
- Q: Which text wins when one was typed before the song was open and the song has its own? → A: The song's. The typed one goes into a new file.
- Q: Is there a question before the switch? → A: No. Nothing is lost, so the person is only told where a text is.
- Q: What if the song can't take a text and no file can be written? → A: The switch is refused with the reason. A switch can wait; a text can't come
  back.
- Q: What happens when the window closes while a text stands only in it? → A: The text goes into a new file and a message says where. When no
  file can be written, the person chooses between going back and closing without the text; going back is preset.
- Q: What does the panel do with a stored value that a field can't show exactly? → A: It keeps the value until the person changes that field. A
  style or tuning that the list lacks is shown with its name.
- Q: What about a text that looks like it holds an access key? → A: It goes into no file and not into the song (MG-4498); the end of a Windows session is the one exception (FR-011). The person is told
  why, and before a close is asked; going back to the text is preset. A switch is refused.
- Q: Is a song that is open read-only changed by the new file? → A: No. The file lies beside the song's data, as it does for *Edit here*.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the brief of the branch in front (Priority: P1)

A person has two versions of a song on two branches, each with its own brief. They switch, look at the brief, change a word, and go back.

**Why this priority**: Today that one word replaces a brief that the person never saw. The old one is out of the panel and out of the newest saved
state.

**Independent Test**: Two branches with different briefs; switch, type one word, save, switch back; compare both briefs.

**Acceptance Scenarios**:

1. **Given** branches A and B with different briefs and A in front, **When** the person switches to B, **Then** the panel shows B's brief.
2. **Given** that switch, **When** the person types one word, it is saved, and they switch back, **Then** B has its own brief with the word, and A's
   brief is unchanged and shown.
3. **Given** B has no brief, **When** the person switches to B, **Then** the panel is empty, and looking stores nothing.
4. **Given** a word typed on A and not saved yet, **When** the person switches to B, **Then** the word is stored with A and is there again on return.

---

### User Story 2 - See the brief of the song that was opened (Priority: P1)

A person starts the studio without a song and opens one from there, or makes one with New song.

**Why this priority**: The panel stays as it was before, so the first word typed replaces the song's brief unseen.

**Independent Test**: Open a song with a brief in a window without a song; the panel shows it; type a word; the stored brief is the old one and the
word.

**Acceptance Scenarios**:

1. **Given** a window without a song and an empty Brief panel, **When** a song with a brief is opened, **Then** the panel shows that brief.
2. **Given** a brief and a plan text typed before a song was open, **When** a song with its own brief and plan text is opened, **Then** the panels
   show the song's texts, each typed text is in a new file in the song folder, and the window names both files.
3. **Given** the same typed texts, **When** a song without a brief and plan text is opened, **Then** the typed texts stay in the panels and are stored
   with the song.
4. **Given** a brief typed in the panel, **When** the person makes a song with New song and gives another brief there, **Then** the panel shows the
   brief given there, and the one typed before is in a new file that the window names.

---

### User Story 3 - No text goes without a word (Priority: P2)

A person pastes a long plan. The song can't take it, so it stands only in the window. The window says so at once. When the person switches the
branch or closes the window, the text goes into a file whose name they are told.

**Why this priority**: It happens seldom, because the limit is large. When it happens, everything written since is gone and nothing says so.

**Independent Test**: A plan text over the size limit; switch the branch; the text is in a named file.

**Acceptance Scenarios**:

1. **Given** a text in the brief or plan panel that the song did not take, **When** the person switches the branch, **Then** the text is kept in a new
   file in the song folder and the window names it.
2. **Given** that no file can be written either, **When** the person switches, **Then** the window stays on its branch, says why, and changes nothing.
3. **Given** a stored brief that cannot be read, **When** its branch or song comes to the front, **Then** the panel is empty and says so; **When** the
   person then types a brief, **Then** the unreadable one is first kept in a new file that the panel names.
4. **Given** a plan text or brief that the song does not take, **When** the person types it, **Then** its panel says that it isn't stored and why,
   and stops saying so when a later text is stored.
5. **Given** such a text, **When** the person closes the window, **Then** the text is kept in a new file, and a message names the file before the
   window closes.
6. **Given** that no file can be written, **When** the person closes the window, **Then** they are asked; "Go back" leaves the window open with the
   text, and only "Close anyway" gives it up.
7. **Given** a plan text or brief typed in a song that is open read-only, **When** the person closes the window, **Then** 5 and 6 hold for it, too.
8. **Given** a stored brief with 112.25 beats per minute, 150.5 seconds and a style that the list lacks, **When** the person changes only the
   mood, **Then** the stored brief differs only in the mood.
9. **Given** a brief with something that looks like an access key, **When** the person switches the branch or closes the window, **Then** no file
   is written, the switch is refused, and the close asks with "Go back" preset.

### Edge Cases

- A song that is open read-only: a text typed since it was opened goes along to the next branch, as MG-4767 decided. A text typed before the song was
  open is kept in a new file as in a song that can be edited; the song itself isn't changed.
- The typed text equals the song's own: nothing is kept or said.
- The person closes the song while text that looks like an access key is in the brief: the window asks, with "Go back" preset. At the end of a
  Windows session there is no question; everything but the key is kept in a file.
- A sign-out from Windows is cancelled after a text was kept without its access key: a later close asks nothing more about that text as long as it is
  unchanged, because the window can't tell this close from the one that belongs to the sign-out. The window said at the sign-out where the text is.
- No file can be written when a song is opened: the typed text is put below the song's plan text in the plan editor, and the window says so.
- The song has no text, does not take the typed one, and no file can be written when it is opened: the text stays in its panel, and the window says
  that it is only there.
- A text that looks like it holds an access key was typed before the song was open: it stays in its panel when the song has no text of its own;
  otherwise it stands below the plan text, where MG-5023 keeps it out of the song. MG-4942 and MG-5023 go into the program
  together, never this one alone.
- The unreadable brief holds something that looks like an access key: no copy is made, the brief stays stored, and the edit isn't stored. The
  panel says so.
- The computer is shut down or the person signs out: a text that stands only in the window goes into a file without a question. When that
  can't be written either, the panel has already said that the text isn't stored; a close that still comes asks as usual. A close behind the
  sign-out writes no second file and asks nothing about a text that was kept. Of a text that looks like it holds an access key only
  that part is lost: the file holds the rest, with [secret] in its place. The panel says at the letter that makes the key that the text isn't stored.
- An ordinary word that only starts like a key ("SK-Bratislava"): it is no key by the rule of MG-4498. It stops no switch and is kept whole.
- A field is changed and changed back: it then holds what it shows.
- A description longer than a brief may be is stored, but can't be read again: scenario 3 of story 3 holds for it. The panel says already at
  the typing that it is too long.
- Two texts kept within one second get different file names; a file that exists is never replaced.
- An old brief written in another layout isn't rewritten by looking at it.
- A stored brief holds a lyric, for which the panel has no field: an edit in another field keeps it.
- The New song window has a Brief panel of its own, which belongs to no branch: it stays as it is.
- The person cancels the switch, or the switch is refused: the panels stay as they are.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a switch of branch the Brief panel MUST show the brief of the branch in front, and be empty when that branch has none.
- **FR-002**: After a song is opened or made, whichever way, the Brief panel MUST show the song's brief, and be empty when there is none and
  nothing was typed.
- **FR-003**: Showing a brief MUST NOT store anything.
- **FR-004**: A brief typed and not stored yet MUST be stored with the branch it was typed on before another branch comes to the front.
- **FR-005**: A brief or plan text typed before a song was open MUST become the song's when the song has none, and otherwise be kept in a new file in
  the song folder that the window names, in the status line and in a notice that stays.
- **FR-006**: A text that the song did not take MUST be kept in a named new file before a switch or a close. When that fails, the switch MUST be
  refused with the reason, and the window MUST NOT close unless the person gives the text up. While such a text is typed, its panel MUST say that
  it isn't stored and why.
- **FR-007**: A stored brief that cannot be read MUST be named, never shown as if it were empty, and be kept in a named new file before a typed brief
  takes its place.
- **FR-008**: Nothing here may contact anyone or change the notes of the song.
- **FR-010**: A value of a stored brief that its field can't show exactly MUST stay as it is until the person changes that field. A style or tuning
  that the list lacks MUST be shown by its name.
- **FR-011**: A text that looks like it holds an access key (the rule of MG-4498) MUST NOT be written to a file by this feature. A typed
  text is refused whole; of a draft that an earlier version stored, only the key goes (MG-5023). Only at the end of a Windows session, where nobody can be asked, is the text written with that part replaced by [secret]. No message MUST
  repeat the key. The panel MUST say that the text isn't stored as soon as the key is recognised, before any save. A switch MUST be refused, and a close MUST ask, with "Go back" preset.
- **FR-009**: The other panels that hold typed text MUST be checked, and the result recorded with the reason.

### Key Entities

- **Brief**: the text and fields that describe the wanted song; one per branch.
- **Plan text**: the text in the plan editor; one per branch.
- **Kept text file**: a new text file in the song folder with a name that says what it holds, why it was kept and when.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test of the fault as found, both branches keep their own brief: 0 briefs replaced that weren't shown.
- **SC-002**: In every scenario above, each typed or stored text can be found again word for word: in a panel, in the song, or in a named file.
- **SC-003**: Switching and opening without typing stores no brief.
- **SC-004**: Taking out each repair turns its test red.

- **SC-006**: With an access key in the plan text and in the brief, 0 files that this feature writes hold it, and both texts are still in the window
  after "Go back".
- **SC-005**: With a text that the song did not take, 0 of 2 ways out of a branch (a switch, a close) lose it without the person's choice.

## Assumptions

- A file in the song folder is the place that MG-4767 chose for a second text; it is used again here so that the person has one place to look.
- The brief of a branch that never had one is empty rather than copied from the branch it came from. Reversible default.
- Panels that write to the main branch while another one is in front are a different fault. MG-4958 repairs it.
- A plan text or brief in a window that never had a song has no song folder to go to. Closing such a window is not changed here.
