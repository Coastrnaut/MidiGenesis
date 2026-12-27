# Feature Specification: An edit that could not be saved survives the end of the session (MG-4370)

**Feature Branch**: `fix/mg-4370-4430-lost-edits`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger row MG-4370 (LOST EDITS). When Windows logs off or shuts down, an edit that was kept after a refused or failed save
is dropped and the close is recorded as normal, so the next start offers nothing. A crash loses it too. Known limit of MG-4132 and
MG-4265 until now (reader HH, 2026-12-23, point 1 of the lost work).

## Background

MG-4132 keeps an edit in the window when its save was refused (somebody else stored a version, a lock) or failed (a full disk). The
person then decides: try again, take it out, or save a recovery copy. When the session ends, nobody is asked. The edit is tried once
more, and when it is refused again it is gone. The close is then recorded as a normal one: the next start says nothing. After a crash
the edit is gone as well.

In this text **unsaved edits** are the edits that such a refused or failed save left in the window. Edits that wait for their first
save (half a second) are stored at the end of the session as before; when that save is refused, they become unsaved edits too.

## Clarifications

### Session 2026-12-23 (documented defaults, reversible)

- Q: Is the close recorded as normal when every unsaved edit is safely kept on the disk? → A: after a refusal, yes: the stored song is whole
  and the offer tells the rest, so the person is asked once, not twice. After a failed save, no, as before: the store itself has a fault.
- Q: After Windows' signal the program can also close its windows itself. Does the close question come then? → A: no. Once the edits are kept,
  the window closes without asking. If the log-off was cancelled, this holds until the next edit; nothing is lost, because the next start
  offers the edits.
- Q: The song has a newer version. Are the edits joined with it? → A: no. They get a branch of their own; joining is the person's own step
  (merge). Applying only the changed parts is MG-4259.
- Q: Are the edits put back one by one? → A: as one version with all names in its label. A kept edit holds only the newest state, because each
  writing holds the whole song and is done while the person works.
- Q: Do the command line and MCP offer kept edits? → A: no, they have no window with unsaved edits. A listing there would be a new command with
  an id of its own.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Windows ends the session while edits are unsaved (Priority: P1)

A person has edits in the window that the song refused. Windows restarts for an update, or the person logs off. At the next start,
the studio says that these edits were not saved and offers them.

**Why this priority**: the work is lost today, without a word, and the record says that everything is fine.

**Independent Test**: in the studio window, another writer stores a version under an edit; Windows' end-of-session signal comes; the
window is gone; a new window opens the song. The offer appears and names the edits; "Put them back" brings back every note.

**Acceptance Scenarios**:

1. **Given** an edit whose save was refused, **When** Windows ends the session, **Then** the edit is kept on the disk before the
   program ends, no question about the edit is shown, and the stored song is unchanged.
2. **Given** scenario 1, **When** the song is opened again, **Then** the studio names the edits, the time and the reason, and offers to put
   them back, save them as a file, keep them for later or discard them.
3. **Given** an edit that waits for its first save, **When** Windows ends the session and that save is refused, **Then** the same as in
   scenarios 1 and 2. (Today it is taken back.)
4. **Given** an edit whose save failed because of the disk, **When** Windows ends the session and the song folder can still take a file or
   the studio's own data folder can, **Then** the same as in scenarios 1 and 2, the close isn't recorded as normal, and the question "Recover song" names the kept edits among its reasons (FR-007).
5. **Given** an edit that can't be kept anywhere, **When** Windows ends the session, **Then** the close isn't recorded as normal, and the
   next start says that the last session did not record a normal close.

---

### User Story 2 - The program crashes while edits are unsaved (Priority: P1)

The studio crashes, or is killed, some seconds after a save was refused. The next start offers the edits.

**Why this priority**: the same loss; the person had seen the edits in the window and the words "They are still in the window".

**Independent Test**: an edit is refused, the window's document goes away without its close, and a new window opens the song: the offer
appears.

**Acceptance Scenarios**:

1. **Given** an edit that has been unsaved for at least one second, **When** the program ends without closing, **Then** the next start
   offers it.
2. **Given** three edits, the last made while the first two were unsaved already, **When** the program ends a second later, **Then** the offer
   names all three, and putting them back brings back all three.

---

### User Story 3 - The person decides about the offer (Priority: P1)

The person reads the offer and chooses. No choice loses anything unless the person confirms it, and newer versions of the song are
never written over.

**Why this priority**: an offer that overwrites somebody else's version would trade one loss for another.

**Independent Test**: each choice once, with the song unchanged since and with a newer version; the stored versions are compared.

**Acceptance Scenarios**:

1. **Given** the song still has the version the edits were made on, **When** the person chooses "Put them back", **Then** the edits are stored
   as a new version of the same branch, Undo takes them out again, and they are not offered any more.
2. **Given** the song has a newer version, **When** the person chooses "Put them back", **Then** the edits are stored on a new branch that
   starts at the version they were made on, the branch shown and its versions are unchanged, and the message names the new branch and how to
   reach it.
3. **Given** the offer, **When** the person chooses "Save as a file...", **Then** the music with the edits is written to a new project file in
   the folder that the person chooses, and the same offer is shown again.
4. **Given** the offer, **When** the person chooses "Keep for later", presses Escape or closes the question, **Then** nothing changes and the
   offer comes again at the next opening.
5. **Given** the offer, **When** the person chooses "Discard..." and confirms, **Then** the edits are deleted and not offered again. Without the
   confirmation nothing is deleted.
6. **Given** a lock or a full disk, **When** the person chooses "Put them back" and it is refused or fails, **Then** the message says why and the edits are offered again at the next
   opening.

---

### User Story 4 - The offer comes from every door (Priority: P2)

The person opens the song from the start screen, as a recent song, or by starting the studio with it. The offer comes each time.

**Why this priority**: a question that comes from one door only is missed by most people (MG-4350).

**Independent Test**: the same song with unsaved edits opened once at the program's start and once from the start screen.

**Acceptance Scenarios**:

1. **Given** a song with unsaved edits, **When** it is opened at the program's start or from the start screen, **Then** the offer comes once
   for each opening until the person has decided.
2. **Given** a song with unsaved edits that is opened read-only, **Then** no offer comes, nothing is changed, and it comes at the next
   opening that can write.
3. **Given** a window that asks no questions, **When** the song is opened, **Then** the status bar names the kept edits and they stay
   (FR-006).

---

### User Story 5 - A normal close stays as it is (Priority: P1)

**Why this priority**: AC-3; most closes have no unsaved edits.

**Independent Test**: edit, normal close, open: no offer, no question, no new file in the song folder.

**Acceptance Scenarios**:

1. **Given** no unsaved edits, **When** the person closes the window or Windows ends the session, **Then** the close is recorded as normal, the
   song folder holds no kept edit, and the next start asks nothing.
2. **Given** unsaved edits, **When** the person saves them after all, or takes them out with Undo, **Then** the kept edit goes away with them.
3. **Given** unsaved edits, **When** the person closes the window and answers "Close anyway (discard)", **Then** the kept edit is deleted.

### Edge Cases

- **The log-off is cancelled** by another program: the window goes on as before, with the edits still in it. A later save removes the kept
  edit.
- **Windows' signal comes twice**, or the program's windows are closed after it: one kept edit, not two, and no question.
- **The edits were stored after all** and the program ended before the kept edit was removed: the newest version holds the same music, so the
  kept edit is removed without an offer.
- **Several sessions ended with unsaved edits**: each is offered on its own, oldest first.
- **The program ends after "Put them back" on a new branch** and before the kept edit was removed: the edits are offered once more (so twice
  in all); nothing is lost.
- **A kept edit can't be read** (a damaged file): it is named, left where it is, and nothing else is stopped by it.
- **Kept edits of another song** in the studio's own data folder are not offered for this one.
- **The version that the edits were made on is gone**: putting back is refused with the reason; "Save as a file..." still works.
- **The branch shown at the next start is another one** than the branch of the edits: treated as a newer version (a new branch is made).
- **A second window or program shows the same song read-only**: it never offers, changes or deletes the first one's kept edit.
- **A damaged song**: it opens read-only, so no offer comes; the kept edit stays.
- **A song outside a song folder** (a classic project): it has the recovery journal; nothing changes here.
- **An edit in its first half second when the program crashes**: lost, as before. Known limit: only the end of the session tries it.
- **A crash in the first second after the refusal**: the edit may be lost. Known limit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While unsaved edits are in the window of a song that can be written, the program MUST keep them on the disk no later than one
  second after the save was refused or failed, and again no later than one second after each further edit.
- **FR-002**: At the end of the Windows session the program MUST try the waiting edits once more, MUST NOT take back or drop edits that are
  refused, and MUST keep them on the disk before it answers the signal. It MUST show no question about these edits then, nor when the program's
  windows are closed after the signal and the edits are kept. The question about a paid answer that only the window holds (MG-4260,
  MG-4399, amendment 002 of MG-345; built by MG-4441) isn't touched by this rule.
- **FR-003**: The kept edit MUST hold the whole music as the window showed it, the names of the edits, the version and branch they were made on,
  the time and the reason. It MUST hold no file path, key, credential or AI request.
- **FR-004**: The place MUST be the song's folder. When nothing can be written there, it MUST be the studio's own data folder, marked for that
  song only.
- **FR-005**: The close MUST be recorded as a normal one only when no edit is unsaved, or when every unsaved edit was refused and is
  kept on the disk. After a failed save, or when the edit could be kept nowhere, it MUST NOT be recorded as normal, and the report of the close
  MUST name the reason. The report MUST NOT say that all edits are saved when some are only kept.
- **FR-006**: Every opening of a song that can write MUST look for its kept edits and, in a window that asks questions, MUST offer each of
  them, oldest first, whatever way the song was opened. A window that asks no questions MUST name them in the status bar and leave them.
- **FR-007**: The question "Recover song" MUST name the kept edits as one of its reasons when it comes for the same song.
- **FR-008**: The offer MUST name the edits, the time and the reason, MUST say what "Put them back" will do in this case, and MUST have the
  choices "Put them back" (default), "Save as a file...", "Keep for later" (Escape and closing the question) and "Discard...". Discard MUST ask
  once more, with keeping as the default.
- **FR-009**: "Put them back" MUST store the edits as one new version of their branch when that branch is shown and still has the version they
  were made on. Otherwise it MUST store them on a new branch from that version. It MUST NOT change or replace any stored version, and locks MUST
  hold as for every edit.
- **FR-010**: A kept edit MUST be deleted only when its music is stored, when the person takes the edits out with Undo, when the person
  answers the close question with "Close anyway (discard)", or when the person confirms Discard. Undo and "Close anyway (discard)" delete only
  the kept edit of this session; one that an earlier session left stays until its own offer is decided. A failed or refused choice MUST leave it.
- **FR-011**: A read-only opening MUST NOT offer, change or delete a kept edit.
- **FR-012**: Nothing MUST be sent, and no provider contacted, by keeping or offering edits.
- **FR-013**: The public pages that name this behaviour MUST change with it: `docs/guides/professional.md` ("Versions and branches", the
  paragraphs on unsaved edits, and "Recovery") and `docs/guides/troubleshooting.md` (after a crash). `docs/guides/privacy-security.md` MUST say
  where a kept edit lies when it names what is kept on the disk.

### Key Entities

- **Kept edit**: the music with the unsaved edits, their names (oldest first), the song and branch, the version they were made on, the time, the
  reason in code and words, and whether the save was refused or failed.
- **Offer**: what the person is asked about one kept edit at the opening.

## Coverage of the ledger's acceptance

| Acceptance | Stories | Requirements |
|---|---|---|
| AC-1 the edit is where the recovery scan reads it, or the close is recorded as not normal and the reason is named | US1, US2 | FR-001 to FR-005, FR-007 |
| AC-2 the next start offers the edit, from every door | US3, US4 | FR-006, FR-008 to FR-011 |
| AC-3 a normal close without kept edits stays as it is | US5 | FR-005, FR-010 |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 4 cases (refused edit, edit waiting for its first save, failed save, crash) the edits of the last session are offered at the
  next start, and putting them back gives exactly the music that the window showed. Today it is 0 of 4.
- **SC-002**: After "Put them back" on a song with a newer version, every version stored before is still there with the same content, and the
  shown branch has the same newest version.
- **SC-003**: An edit is on the disk within 1 second after its save was refused, for the songs of the tests.
- **SC-004**: From 2 of 2 doors (program start, start screen) the offer comes, once for each opening.
- **SC-005**: After a normal close without unsaved edits there are 0 offers, 0 new files in the song folder and 1 record of a normal close.
- **SC-006**: Of the 4 choices, 0 delete a kept edit without the music being stored or the person's confirmation.
- **SC-007**: Each planted fault (the close recorded as normal and nothing kept; no offer from one door; the newer version written over; a kept
  edit left after a save) makes its named test fail.
- **SC-008**: The three pages of FR-013 say where unsaved edits are kept and when they are offered (checked by reading), and keeping or
  offering edits makes 0 requests (FR-012).

## Assumptions

- **Border to MG-4259** (a refused save keeps the edit until the person decides; specified, not built): MG-4259 adds the list of kept edits in
  the running window, "apply only what the edit changed" and the badge. This feature uses the same folder and the same names for the parts of
  a kept edit, so that MG-4259 can extend it. Whichever is built second adapts to the first (MG-4259, Assumptions).
- **Border to MG-4355** (recovery files of classic projects): not touched.
- **Border to MG-4356** (one refused edit takes the good ones with it): the unsaved edits are kept and put back together, as one version. Taking
  the good ones out of the group is MG-4356.
- MG-4350 is built: every door runs the same steps after opening. This feature's offer is one of them.
- "Put them back" makes one version of all the edits, not one for each. The names of all of them are in its label. A kept edit holds only the
  newest state of the music, so that it stays small.
- One second is the time until an edit is kept, because each writing holds the whole song.
- The portable archive holds only stored versions; a kept edit isn't in it.
- No studio window asks questions in the smoke test and in automatic runs; there the edits stay kept and the status bar names them.
- The command line and MCP don't offer kept edits; they hold no window with unsaved edits. A later id can add a listing.
