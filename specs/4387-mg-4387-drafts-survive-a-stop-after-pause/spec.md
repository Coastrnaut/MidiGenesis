# Feature Specification: Drafts survive when the program stops after a pause

**Feature Branch**: `spec/next-answers` (specification only; the build gets its own branch)

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4387: "Pause and 'Save and close' of an AI session store a state without the drafts, and only the newest state is read. If the program is then killed, the draft of the brief and the recorded
provider are gone. A normal close writes them again. Read, not reproduced." AC-1: Pause, then the program is killed: after the next start the draft of the brief and the recorded provider are there. AC-2: the same after
"Save and close". AC-3: a normal close works as today.

## Background

While a person types a brief or a plan, the studio keeps the text in automatic records of the song, by default every 10 seconds. Such a record also holds the provider that the person chose for the song, what the
composer remembers of its session, and the text of the plan editor. The next start reads the newest record of the shown branch.

Today (read, not reproduced):

- Pause in Run controls writes a record without these texts (`src/orchestration/pause_resume.cpp:149`). It is the newest one, so it hides the one before it (`src/workspace/plan_bridge.cpp:247-253`).
- The window doesn't write its texts again until something changes in them (`src/workspace/checkpoint_scheduler.cpp:45-48`). The person pauses and leaves the computer; nothing changes for hours. If the program or the computer stops
  now, the brief and the recorded provider are gone.
- "Save and close" was mended by MG-4405, in part: it carries the texts of the newest record along (`src/orchestration/session_controls.cpp:277-306`). They are still lost when the run was paused before (then the newest record is the
  empty one of Pause), and when the song changed after the texts were recorded (`:304`).
- The program doesn't even have to stop. After Pause the person shows another branch and comes back. The window writes nothing when it leaves, because nothing has changed (`src/gui/document.cpp:1467`), and on the way back it reads the
  newest record of the branch (`:1474`): the brief and the provider are gone, in a running program.
- The same empty record is written by an autonomous session at each result on its draft branch (`src/orchestration/autonomy/autonomous_mode.cpp:263`, `src/orchestration/autonomy/autonomy_loop.cpp:729`). It hides what the person typed
  while that branch was shown.
- A text typed in the last seconds before Pause is in no record at all.

## Words

- **Typed text**: everything of the person that an automatic record holds and that isn't part of a version yet: the brief, the chosen provider, the text of the plan editor, the composer's session.
- **Automatic record**: a record of the version and of the typed text.
- **Record of the run**: an automatic record that Run controls or an AI session write, not the window.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default (lead's standing rule); all are reversible.

- Q: Should the record carry the text, or should the next start look further back for it? → A: Carry it. The first record of the next start would hide the older text again, and other readers of the newest record would each need the same search.
- Q: Is text carried that was typed on an older version of the song? → A: Yes, as the window itself does. Losing it is worse than seeing it twice.
- Q: Does it hold for a record that a command or another program asks for without text? → A: No. Such a caller gets what it asks for, and MG-4350 tells the window's records from theirs by it.
- Q: What about text of the last seconds before Pause? → A: The window stores it at the press, before the pause.
- Q: Does Pause stop when that fails? → A: No. Pausing protects the person's money and song; the text is still in the window, and Run controls say that it isn't kept yet.

### Session 2026-12-25

From research's review (JPEND/HH.md); reversible defaults.

- Q: Is Resume a record of the run, too? → A: Yes. Since MG-2454 it writes one. It carries the text in the same step, and it must not fail because of that text, since the run goes on already.
- Q: The newest record has no text, but an older one has. Which one counts? → A: The newest one that holds a text record, for the open and for carrying. A song that an older version left like this gets its text back. This replaces the first answer above: the text is carried and also looked up.
- Q: Does an emptied text count as a text record? → A: Yes. Nothing older comes back.
- Q: Does typed text that can't be read stop the open of the song? → A: No. It is passed over, the song opens with the newest text that can be read, and the damaged record stays in the file. MG-4743 names it to the person.

### Session 2026-12-26

The lead's decision, reversible, made when this feature met MG-4743 (a song with a damaged draft opens).

- Q: MG-4743 refused a Resume over damaged typed text. Which holds? → A: This feature: a record of the run takes the text over by name, unread, and the run goes on. The damaged record and its bytes are the same afterwards, byte for byte.
- Q: What writes a new text made from the one it reads, for example a command that saves one more text? → A: It refuses while a newer text is damaged (MG-4743, FR-005), so that nobody takes the new text for the whole of what was there. The window's own records don't refuse: over a damaged text they hold no text until the person types something, and then only that (MG-4743, FR-011).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pause, and nothing typed is lost (Priority: P1)

A person has described a song and chosen a provider. An AI session works on it. They press Pause and go home. At night the computer restarts for an update. The next day the brief and the provider are there.

**Why this priority**: A pause is the moment at which people trust the program to have kept everything.

**Independent Test**: Type a brief, choose a provider, press Pause, take the studio away without a close, open the song again.

**Acceptance Scenarios**:

1. **Given** a brief and a provider in the song, **When** the person presses Pause and the program is killed, **Then** the next start shows the same brief and the same provider.
2. **Given** that a task still ran when Pause was pressed, and the pause came into force later, **Then** the same.
3. **Given** text typed right before Pause, **Then** it is there, too.
4. **Given** that notes were changed after the brief was typed, **Then** the brief is still there.
5. **Given** a paused run, **When** the person shows another branch and comes back, without any stop of the program, **Then** the brief and the provider are there.
6. **Given** a paused run, **When** the person presses Resume and the program is killed, **Then** the text is there, also when it was stored at the moment of Resume.
7. **Given** a song in which an older version left a record without text after the text, **When** it is opened, **Then** the text is there.

---

### User Story 2 - "Save and close" keeps it in every order (Priority: P1)

The person pauses first and presses "Save and close" later. The closing stops at a question, or the program is killed before the window has closed. Nothing typed is lost.

**Why this priority**: The button says "Save".

**Independent Test**: Pause, then "Save and close" with a closing question; go back; take the studio away without a close; open the song again.

**Acceptance Scenarios**:

1. **Given** a paused run and typed text, **When** the person presses "Save and close" and the program is killed before the window has closed, **Then** the next start has the text.
2. **Given** that the song got a new version after the text was recorded, **Then** the same.
3. **Given** that the closing works, **Then** the record of a normal close is written as today, and the next start asks nothing.

---

### User Story 3 - An AI session doesn't hide typed text (Priority: P2)

An autonomous session works on its draft branch. The person looks at this branch and types into the plan editor. The session stores its next result. The typed text stays.

**Why this priority**: Same fault, rarer way.

**Independent Test**: Text on the draft branch, one staged result of a stand-in, take the studio away without a close, open the song on that branch.

**Acceptance Scenarios**:

1. **Given** typed text on the session's branch, **When** the session stores a result and the program is killed, **Then** the text is there when that branch is shown.
2. **Given** typed text on another branch, **Then** it isn't touched, and it doesn't appear on the session's branch.

### Edge Cases

- No typed text at all: the record holds none, as today.
- The person emptied the brief: the empty brief is the newest text, and an older one doesn't come back.
- The typed text of the last record is damaged: Pause and Resume work. They must never fail because of a text that they only carry along.
- Typed text that can't be read never stops the open: the song opens with the newest text that can be read, and the record stays in the file. The sentence that names it, and says that an older text is offered, is MG-4743's.
- The typed text can't be stored at Pause (a full disk): the run is paused if that is possible, Run controls say that the text isn't kept yet, and the window tries again as today.
- The person types on after Pause: the window's own record follows, as today.
- A song that an older version left with an empty newest record gets its text back at the next open (FR-012), unless a window has written since.
- A record that another program writes by command without a text stays as it is asked for: a record without text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A record of the run MUST hold the typed text of the newest record of the same branch that has a text record, unchanged and complete.
- **FR-002**: This MUST hold for Pause, also when the pause comes into force later; for Resume; for "Save and close"; and for each result that an autonomous session stores.
- **FR-003**: It MUST hold no matter whether the song has got a new version since the text was recorded.
- **FR-004**: Finding the newest text and writing the record MUST be one step, so that a record of the window in between is never hidden.
- **FR-005**: When the person presses Pause or "Save and close", the window MUST first store typed text that is in no record yet.
- **FR-006**: When FR-005 fails, the pause MUST go on, and Run controls MUST say that the typed text isn't kept yet, with the reason.
- **FR-007**: Typed text of one branch MUST NOT get to another one.
- **FR-008**: Text that can't be read MUST NOT stop Pause, Resume, "Save and close", an AI session or the open of the song. The record that holds it MUST stay in the file, and its bytes MUST be the same as before, byte for byte.
- **FR-009**: The window's own records, the record of a normal close and the question at the next start MUST stay as they are. A record of the run MUST NOT count as a normal close.
- **FR-010**: Nothing may be sent to an AI because of this feature.
- **FR-011**: The user guide MUST say that Pause keeps what was typed.
- **FR-012** (AC-4): When the newest record of a branch has no text record, everything that reads the typed text of the branch MUST use the newest older one of that branch that has one and can be read. An emptied text counts as a text record.

### Which test shows each requirement as broken

After a record without text, an older text still comes back (FR-012). So the four window tests of Pause and "Save and close" don't only open the song again: before that they read the text in the record of the run itself, the newest stage record of the newest version.

"Killed" means: the window is taken away without its close, as `tests/gui/test_save_and_close_closes.cpp` does it, and the song is opened again.

| Requirement | Test on the person's way | Planted fault that turns exactly it red |
|---|---|---|
| FR-001, FR-002 | `backlog.mg_4387.ac01_pause_then_killed`: brief and provider, the plan text too, all recorded; Pause; the pause's record holds all three; killed; they are there | Pause writes a record without the text (today's code) |
| FR-001, FR-002 | `backlog.mg_4387.ac01_pause_other_branch_and_back`: Pause; the pause's record holds the brief; show another branch, come back; both are there | Pause writes a record without the text (the same plant as above; it turns both red) |
| FR-002 | `backlog.mg_4387.ac01_late_pause`: a task runs at Pause and ends later; the record made then holds the text typed after the press; killed; it is there | The text is taken at the press and not when the pause comes into force |
| FR-002, FR-003 | `backlog.mg_4387.ac02_paused_then_save_close`: Pause, a new version, "Save and close", back at the question; the record made for the new version holds the text; killed; it is there | "Save and close" keeps the text of the same version only (today's code) |
| FR-002, FR-007 | `backlog.mg_4387.ac01_autonomous_result`: text on both branches, one stored result, killed; each branch has its own text | The autonomous session writes a record without the text |
| FR-004 | `backlog.mg_4387.ac01_one_step`: a record of the window comes between; the newer text wins | The text is read before the write begins |
| FR-005 | `backlog.mg_4387.ac01_typed_just_before`: type, Pause at once, killed; the last word is there | Pause doesn't ask the window |
| FR-005 (while the composer works) | `backlog.mg_4387.ac01_typed_during_a_run`: a paid request is on its way; type, Pause or "Save and close"; the press has stored the last word | Pause or "Save and close" of a composer run doesn't ask the window |
| FR-006 | `backlog.mg_4387.ac01_text_not_stored`: storing the text fails once; paused, the sentence is shown, and the next record has the text | The failure is swallowed |
| FR-008 | `backlog.mg_4387.ac01_damaged_text`: the stored text is damaged; Pause, Resume and "Save and close" work, and the damaged record and its bytes are unchanged | The text is read and checked before it is carried; the damaged bytes are changed by the record |
| FR-002, FR-004, FR-008 | `backlog.mg_4387.ac01_resume`: the window stores new text before every write of Resume; no write hides it. Damaged text at Resume: `ac01_damaged_text` | Resume reads the text and writes it later (the code of main since MG-2454) |
| FR-008 (open) | `backlog.mg_4387.ac01_damaged_text`: the open and the recovery check go on | The open reads the newest text and gives its error back |
| FR-012 | `backlog.mg_4387.ac04_empty_newest`: a text, then two records without one; the open and the next record of a run have the text; an emptied text stays empty; the other branch has its own | Only the newest record is read |
| FR-009 | `backlog.mg_4387.ac03_normal_close`: a normal close and a next start without a question, the text is there; after a kill the question comes | The record of the run is written as a normal close |
| FR-010 | `backlog.mg_4387.ac01_nothing_sent`: a counting stand-in sees no call at Pause and "Save and close" | The provider is asked for its state |
| FR-011 | `backlog.mg_4387.ac01_page`: the sentence is in the guide | The sentence is missing |

A fault at the place that all these ways share (the record of the pause) also turns other tests red that pass through it; the table names the test that must turn red.

### Key Entities

- **Automatic record**: branch, version, reason, session, time, typed text. No new field.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested order of Pause, "Save and close" and a new version, 100% of the typed text is there after a kill.
- **SC-002**: Text typed one second before Pause is there after a kill right after it.
- **SC-003**: Pause, Resume and the open work in all tests in which the typed text is damaged; Pause also when the text can't be stored.
- **SC-004**: The tests of MG-343, MG-345, MG-370 and MG-4405 pass unchanged.

## Assumptions

- The text of an older version is carried, too. MG-4405 didn't do so, because the text might already be part of the newer version. The window itself always carries it (`checkpoint_scheduler.cpp:53`), so after a normal close it is there in both cases.
  Losing it is worse than seeing it twice.
- FR-012 comes from MG-4555 (AC-2 there), which builds on this feature and keeps the sentences about the origin of the text. MG-2454 and MG-326 (passed) said that a record without text, or with text of another kind, hides the older one; the tests that said so are changed and named in tasks.md.
- MG-370 (passed) and MG-4405 (built, not recorded yet) describe the old record. Their specs aren't edited; each gets an amendment at the build.
- **The Brief tab doesn't show a stored brief by itself** after an open or a change of the branch, and the first letter typed then replaces the stored brief. Found while writing the tests; MG-4942 repairs it. The tests here read the song's stored text, and the plan text in its editor.
- **Neighbors**: MG-4405 owns "Save and close closes the window". MG-4370 and MG-4259 own edits of notes that couldn't be saved; they lie in files of their own, not in this record. MG-4416 reads the stored plan of the command line from the typed text of its
  draft branch (`src/cli/studio/studio_song.cpp:264`); this feature only makes it safer. MG-4350 reads the reason of the record; it stays. MG-4441 asks at closing about running requests. MG-4449 (reserved) names the record of Pause as its second half; this feature does that half.
- **Public page**: `docs/guides/ai-composer.md` (session controls, "A checkpoint is saved every 10 seconds", the table row "Save & close"). It changes by one sentence.
- **On the main of 2026-12-31**: line numbers in this folder are those of the day they were read. MG-4743's sentences aren't on this branch: a damaged text still opens the song read-only with MG-4049's damage message. A set without any text no longer hides an older one; MG-5220 has that rule.
- **For the lead**: nothing has to be decided before the build. User Story 3 goes beyond the ledger's two places, because it is the same line of code in two more.
