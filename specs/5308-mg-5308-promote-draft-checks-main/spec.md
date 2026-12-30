# Feature Specification: Promote draft never takes a main that changed after the person saw it

**Feature Branch**: `feat/mg-5308-promote-checks-main`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5308: "Promote draft in the window reads main again at the click, so a main that changed after the person saw it is taken without
a word. Promote draft never takes a main that changed after the person saw it without saying so; it names the change and asks first."

## Clarifications

### Session 2026-12-29

- Q: The window shows the draft, not main. Which main did the person see? → A: The one the window last showed; when it showed none since the song was opened, main as it was at the
  opening (FR-001). The studio knows no better one, and a question that comes too often is the smaller harm.
- Q: Refuse, or ask? → A: Ask. The merge keeps both sides, so a yes is a sensible answer. A refusal would send the person round once more for nothing.
- Q: One question or two? → A: The first question of today stays as it is. The one about the changed main comes after it, only when there is a change.
- Q: The new main and the draft are in conflict. Does the question come before that refusal? → A: Yes. The change is named first; after a yes the refusal of today follows. Nothing is stored
  in either case.
- Q: Does a No count for later presses? → A: No is only for this press. When the window then shows the new main, the person has seen it, and the next press doesn't ask about it. While
  the window shows another branch, the next press asks again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The changed main is named before the draft goes in (Priority: P1)

A person works in the studio with a session's draft. Meanwhile another program or another part of the studio stores a new
version of main. The window still shows the old one. The person presses **Promote draft**. The studio says that main changed, names what
changed, and asks whether the draft should go into the main as it is now.

**Why this priority**: today the draft goes into a main the person never saw. Nothing is lost from main, but the result is a song nobody decided on.

**Independent Test**: open a song, let another writer change one note of main, press **Promote draft** in the real window.

**Acceptance Scenarios**:

1. **Given** the window shows main and another program has stored a new version of main, **When** the person presses **Promote draft** and says
   yes to the first question, **Then** a second question names the changed places (track and bars) and No is the default answer.
2. **Given** that second question, **When** the person says No (or Escape), **Then** main and the draft are unchanged, the status line says so,
   and the window shows the new main.
3. **Given** that second question, **When** the person says yes, **Then** the draft is merged into the new main, and the other program's change
   is still in main.
4. **Given** the person said No and looked at the new main, **When** they press **Promote draft** again, **Then** the second question doesn't come again.

---

### User Story 2 - Main changes while a question is open (Priority: P2)

Main can also change between the second question, or the question about places that may sound wrong, and the answer. A yes counts only for the
main that the question was about.

**Why this priority**: today this ends in a refusal without the name of the change. Nothing is lost, but the person has to find out what happened.

**Independent Test**: let another writer change main while a question of **Promote draft** is open, then answer yes.

**Acceptance Scenarios**:

1. **Given** the second question is open, **When** main changes again and the person says yes, **Then** nothing is stored and the question comes
   again with the newer change.
2. **Given** the question about places that may sound wrong is open, **When** main changes and the person says yes, **Then** nothing is stored,
   the changed main is named and asked first, and the places are asked again for the new main.

---

### User Story 3 - Nothing changed, nothing asked (Priority: P2)

**Why this priority**: a question that comes without need is soon answered without reading.

**Independent Test**: promote with an unchanged main, and with an edit of the person's own that is stored at the click.

**Acceptance Scenarios**:

1. **Given** main is as the window shows it, **When** the person presses **Promote draft**, **Then** only the questions of today come.
2. **Given** an edit of the person that is not yet stored, **When** they press **Promote draft**, **Then** the edit is stored first and is not
   named as a change.

### Edge Cases

- The window shows another branch (often the draft itself): the main it last showed counts. If it hasn't shown main since the song was opened,
  main as it was at the opening counts.
- The person promoted before while the window showed the draft: the main made by that promotion counts as seen.
- Main has a new version with the same content as the one shown: nothing to name, no question.
- The version shown before, or the way it differs, can't be read: the question still comes and says that the change can't be named.
- Very many changes: the question names the first 12 places and the number of the others.
- Main goes on changing: each change is asked; every No ends it. The studio never tries again without the person.
- The person has an unsaved edit and main has changed: the edit can't be stored, so nothing is promoted and the edit stays (as today).
- The song is open for reading only: the refusal of today, no question before it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before **Promote draft** in the window stores anything, it MUST compare main with the main that the window last showed.
- **FR-002**: When the content differs, it MUST ask first, with No as the default answer and for Escape. The question names every changed
  place in plain words: notes by track and bars, tracks, chords and sections by bar, locks, and song settings; at most 12, then the number of the others.
- **FR-003**: A yes MUST count only for the version of main that the question was about. When main has changed again at the time of the store,
  nothing is stored and the person is asked again, with the newer change.
- **FR-004**: After a No, main and the draft MUST be unchanged, but for an edit of the person that was stored at the press, and the status line says that nothing was promoted. When the window shows main, it shows the new main then.
- **FR-005**: When the content is the same, no question comes. The person's own edit, stored at the click, is never named as a change.
- **FR-006**: A change that can't be named MUST be asked too, and the question says that it can't be named.
- **FR-007**: The other rules of a promotion stay: conflicts refuse, material locked in main stays, places that may sound wrong are asked, and
  version and record are stored in one step.
- **FR-008**: The feature sends nothing and stores nothing beyond the promotion the person said yes to.

### How each requirement is shown

In the real window, with a song of the test and a second writer on it (`tests/gui/test_mg5308_changed_main.cpp`).

| Requirement | Test | Before the change, by reading |
|---|---|---|
| FR-001, FR-002, FR-007 | `namesTheChangeAndMerges` | one question, stored without a word |
| FR-002, FR-004 | `noKeepsMain` (with the real question box; No is the default) | stored |
| FR-001 | `windowOnTheDraft` | stored |
| FR-003 | `mainChangesWhileAsked`, `mainChangesDuringThePlaces` | the refusal without a name |
| FR-005 | `sameContentAsksNothing`; `promoteStoresPendingEditFirst` of `test_journey_followups` as it is | green at once; plant: compare the ids only |
| FR-002, FR-006 | `placesInWords` (the list itself), `longListAndNoName` (the question) | doesn't exist |
| FR-008 | no code that sends; `noKeepsMain` compares the number of versions | - |

### Key Entities

- **Main as last seen**: the version of main the window last showed in this session of the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested cases with a main changed by another writer, no version is stored before a yes to a question that names the change.
- **SC-002**: After a No, main is the same as before the press, and the draft is the same but for an edit of the person that was stored at the press.
- **SC-003**: After a yes, both the other writer's change and the draft's change are in main.
- **SC-004**: With an unchanged main the number of questions is the same as before this feature.

## Assumptions

- Scope: only **Promote draft**. **Edit > Merge from branch** and **Edit > Promote candidate** in the window are not covered; they are left to MG-5350.
- The two commands that promote or merge (the workspace command and the tools for a connected assistant) already need the reviewed version of the
  target and refuse another one. They stay as they are.
- "Saw" means that the window showed that version. The studio can't know whether the person looked.
- MG-4704 (promotion through the merge) is the base. Its contract promises a refusal "since the person's window read it"; this feature
  makes that true for the window by a question in place of a silent take.
- What a window showed last isn't kept after the song is closed: a song opens with the newest main.
- The wording waits for the owner's yes.
