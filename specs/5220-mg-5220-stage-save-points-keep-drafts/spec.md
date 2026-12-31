# Feature Specification: Save points by stage keep the drafts

**Feature Branch**: `feat/checkpoint-keeps-drafts`

**Created**: 2026-12-31

**Status**: Draft

**Input**: MG-5220 (LOST WORK): "The save points written by stage pass no drafts, so a draft kept on that branch, also a paid run's resume record, is lost if the program ends after them." AC-1 to AC-5 of its ledger entry, and finding 4 of the outside reading of group 3 (31 December 2026, by reading, not run).

## Base

This feature stands on MG-4387 (`specs/4387-mg-4387-drafts-survive-a-stop-after-pause/`), which is on the same branch. MG-4387 says what a record of a run is, that it takes the typed text over in one step, and that a record without text hides nothing. Its words ("typed text", "automatic record", "record of the run") mean the same here. This page doesn't repeat it. It adds what MG-4387 doesn't say or doesn't test:

- the paid run's resume record as part of the typed text;
- "Save and close" without a pause before it, on a song with a newer version than the text's record;
- the album loop and the autonomous session while **another** branch is in front, up to the reopening;
- a text that was applied already isn't called a draft;
- a song that today's program has already reopened, so that a start mark without text lies on top.

## Clarifications

### Session 2026-12-31

Nobody was asked. Each answer is the careful one and can be taken back.

- Q: Which content of a record counts as typed text? → A: Everything except the window's own view (which track is shown). A record with only the view, or with nothing, comes from a window that found no text.
- Q: Is an older text that comes back shown at once, or only offered with a button? → A: Shown at once, as a text is restored after any stop, and named with its time. Nothing is applied by itself.
- Q: Does an applied plan leave the editor? → A: No. It stays, as after a normal close; only the word "draft" is wrong for it.
- Q: How is "a version was made from this text" judged? → A: By the plan that the version stores, not by its notes, over the versions of the branch from the one on which the text was first recorded up to the newest one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An AI session saves a stage, and nothing typed is lost (Priority: P1)

A person has typed a plan on the branch that an AI session works on, and a paid composer run was paused there. They look at another branch. The session stores its next results. Then the program stops. After the next start they go to that branch: the plan is in the editor, and the paid run can still be resumed.

**Why this priority**: Work that was typed and work that was paid for disappears without a word.

**Independent Test**: Text and a resume record on the session's branch, main in front, one step of the album loop and one staged result, stop without a close, open again, go to the branch.

**Acceptance Scenarios**:

1. **Given** a typed plan and the resume record of a paid run on the session's branch, **When** the album loop stores a step and the program stops, **Then** both are there after the next start.
2. **Given** the same, **When** an autonomous session stores a staged result and the program stops, **Then** both are there after the next start.
3. **Given** that main is in front the whole time, **When** the person goes to the session's branch after the next start, **Then** the editor shows that branch's plan, and main shows its own.
4. **Given** ten stored steps in a row, **Then** the text is as it was before the first one.

---

### User Story 2 - "Save and close" on a song that went on (Priority: P1)

A person has typed a plan. Then the notes changed, so the song has a newer version than the record that holds the plan. They press "Save and close" in Run controls, and the program is stopped before the window has closed.

**Why this priority**: The button says "Save".

**Independent Test**: Text recorded, one more version, "Save and close" of a run that isn't paused, stop, open again.

**Acceptance Scenarios**:

1. **Given** a recorded plan and a newer version of the song, **When** the person presses "Save and close" and the program stops, **Then** the plan is there after the next start.
2. **Given** a damaged text, **When** any of the three ways writes its record, **Then** the record names the same text, and the bytes of the text are the same as before.

---

### User Story 3 - What was applied isn't called a draft (Priority: P2)

A person has typed a plan and applied it. Later the session stored newer versions on that branch. When the song is opened again, the editor still holds that plan. The program doesn't call it a draft that was never compiled, because it was.

**Why this priority**: Since the text is now always carried along, an applied plan comes back more often. A person who reads "draft (not compiled)" may apply it again over the newer work.

**Independent Test**: Record a plan, apply it, store a newer version with another plan, open again, read the line under the editor.

**Acceptance Scenarios**:

1. **Given** a plan that was applied, then a newer version from another plan, **When** the song is opened again, **Then** the line under the editor says that an earlier version was made from this text.
2. **Given** a plan that was never applied, **Then** the line calls it a draft, as today.
3. **Given** a plan that was applied, then another plan that was applied, and then the first text typed anew, **Then** the line calls it a draft: the person wants to go back to it.

---

### User Story 4 - A song that lost sight of its text gets it back (Priority: P2)

The older program had hidden a typed plan and was opened once more, with an empty editor. The person opens the song with this program. The plan is back in the editor, and the window says when it was saved.

**Why this priority**: The text is still in the song's file, and nobody told the person.

**Independent Test**: A song with a text, a record without text and a start mark that holds only the window's view; open it.

**Acceptance Scenarios**:

1. **Given** such a song, **When** it is opened, **Then** the text is shown, and the window says that it is an older text, with the time at which it was saved.
2. **Given** the next opening after that, **Then** the text is there and nothing is said again.
3. **Given** that the person had emptied the text, **Then** nothing older comes back, and nothing is said.
4. **Given** that the older text had been applied, **Then** nothing is said about it.
5. **Given** that a brief, a provider or a composer session was recorded after the text was hidden, **Then** the older text stays hidden (see Assumptions).

### Edge Cases

- The typed text of the session's branch is damaged: the record is written, the bytes stay, and nobody writes a new text from an older one (MG-4387).
- The same branch is in front: the window's own next record follows as today.
- The song has never had a typed text: nothing is shown, nothing is said, and the opening takes no noticeable time longer.
- A song that is opened read-only: the text is shown and named, and nothing is written.
- When it can't be told whether a text was applied (more versions than the bound of FR-011, or a text that marks the song as private while the song isn't), it is called a draft. Saying "draft" once too often is better than hiding one.
- The pad and bass guard changed the plan when it was applied: the stored plan is another text, so the typed one is called a draft, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1, AC-2): Each step of the album loop and each staged result of an autonomous session MUST write its record as a record of the run in the sense of MG-4387 FR-001 and FR-004, by the same one way as Pause, Resume and "Save and close".
- **FR-002** (AC-1): This MUST include the resume record of a paid composer run.
- **FR-003** (AC-3): "Save and close" MUST keep the text also when the song has a newer version than the text's record, whether or not the run was paused before.
- **FR-004** (AC-4): The text MUST stay on the branch on which it was typed, also while another branch is in front, and MUST be shown when that branch is shown after a stop.
- **FR-005** (AC-5): A text that can't be read MUST be named again by the record, and its bytes MUST stay the same.
- **FR-006** (AC-5): After an opening or a change of the branch, the window MUST NOT call the restored plan text a draft when a version of that branch was made from it since the text was first recorded. It MUST say that an earlier version was made from it.
- **FR-007** (AC-5): A text that was recorded anew after a later version MUST be called a draft again.
- **FR-008**: A record that holds no typed text (nothing, or only the window's view) MUST NOT hide an older text. An emptied text is a typed text.
- **FR-009**: When FR-008 brings back a text, the window MUST say so once, with the branch, the time at which that text was saved, and what it is (song text, brief, provider, composer session). It MUST NOT show it without these words. An applied plan alone, or texts that are all empty, need no words. A song that is opened read-only keeps no record of the opening, so there the words come at each opening.
- **FR-010**: Nothing may be sent to an AI and no run may start because of this feature.
- **FR-011**: Reading the older records MUST be bounded: at most 512 different texts and 4096 versions of a branch are looked at for one answer. Beyond the bound the program behaves as if no older text were there, and nothing in the file changes.

### Which test shows each requirement as broken

| Requirement | Test | Planted fault that turns it red |
|---|---|---|
| FR-001, FR-002, FR-004 | `backlog.mg_5220.ac04_other_branch_in_front` (window, song file, stop, reopening) and `backlog.mg_5220.ac01_stage_keeps_resume_record` | The album loop or the staged result writes a record without the text (the code before MG-4387) |
| FR-003 | `backlog.mg_5220.ac03_newer_version` | "Save and close" keeps the text of the same version only |
| FR-005 | `backlog.mg_5220.ac05_damaged_text` | The text is read before it is carried |
| FR-006, FR-007 | `backlog.mg_5220.ac05_applied` (rule) and `backlog.mg_5220.ac05_applied_window` (words) | Only the newest version is asked; or each version of the branch is asked |
| FR-008 | `backlog.mg_5220.start_mark_hides_nothing` | A record without typed text counts as an emptied text; or an emptied text doesn't count |
| FR-009 | `backlog.mg_5220.older_text_named` | The text is shown without the words |
| FR-011 | `backlog.mg_5220.start_mark_hides_nothing` | No bound |

FR-010 is covered by MG-4387's `backlog.mg_4387.ac01_nothing_sent`; this feature calls no model.

### Key Entities

- **Start mark**: the automatic record that the window writes when a song or a branch is opened. After an older program had hidden the text, it holds no typed text.
- **Applied text**: a plan text from which a version of the same branch was made, not before the text was first recorded.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested order of album loop steps, staged results, "Save and close", new versions and a change of the branch in front, 100% of the typed text and the resume record is there after a stop.
- **SC-002**: No tested reopening calls an applied plan a draft, and no tested reopening hides a plan that was never applied.
- **SC-003**: A text that comes back from under a start mark is named with its time in 100% of the tested openings, once.
- **SC-004**: The tests of MG-4387, MG-343, MG-346, MG-2454, MG-4350 and MG-4405 pass. Two expectations change, one of MG-4387 and one of MG-2454: a set without any text no longer counts as an emptied one. tasks.md names both.

## Assumptions

- **Why "never typed" and "emptied" can be told apart**: the window never removes a text from its set. When the person empties the editor or the brief, an empty text stays in the set under its name. Read in the code of 31 December 2026: nothing outside the tests removes one. A set without any typed text can therefore only come from a window that found none.
- **Known limit**: once a brief, a provider, a composer session or a plan was recorded on top, the older text stays hidden. Mixing an old plan with a newer brief, or an old paid run's resume record with a newer session, could offer work that the person has left behind. The older bytes stay in the song's file.
- **Second known limit**: an older program that went from a branch with a plan to one whose plan was hidden emptied the editor and recorded that as an emptied text. This can't be told apart from a person who emptied it, so the older text stays hidden there, too.
- **Third known limit**: a program step that adds something to a branch without showing it (a composer answer for a branch that isn't in front, a command) records the older text with it. The window then finds the text on top and shows it without the words of FR-009. This can happen once, in a song that an older program had left so.
- **Fourth known limit**: a command can record a draft that is no draft of this program (`checkpoint.create`). The program passes it over and goes on with the older text, which is no text of a hidden opening, so the words of FR-009 don't come. MG-4743 (FR-003, FR-004) names that record at the opening and says that an older draft is shown. After the window's next record nothing is said any more, because the older text is the newest again.
- **Fifth known limit**: "composer session" stands for everything of the composer that isn't the brief or the provider, also for the resume record of a paid run that an older program had hidden. The words don't say that a run can be resumed; the session panel does, and it asks before it sends anything.
- **A damaged text under the window**: the window's records never continue an older text while a newer one is damaged. MG-4743 (FR-011) says what they hold.
- **Words**: MG-1638 (group 3, not on this branch) names an unsaved draft at an opening. When both are on one branch, its question "was it applied?" and its reading of the newest record go through this feature's rule; tasks.md names the two places.
- **Neighbours**: MG-4387 owns the way of writing and reading; MG-4743 names damaged drafts; MG-2454 owns the age of a text; MG-4405 owns the closing of the window; MG-4942 owns what the Brief tab shows.
