# Feature Specification: A broken draft reopens as a draft; the song you hear is the last accepted version

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1638 (ledger AC-3, source CAP-0229, owner-start): "Reopening a broken draft shows it as a draft, and the
audible song is the last accepted version." Test `backlog.cap_0229.ac03_broken_draft_reopens_as_draft`. Fail: the
broken draft plays as the song.

Reading used (smallest testable): a "draft" is the unsaved song text kept with the workspace's latest checkpoint (the
song-text editor draft that the studio restores on reopen, MG-328). It is "broken" when it does not compile, or when the
stored draft cannot be read at all. Already on main: the studio restores the draft text into the editor and opens the
accepted head as the song. Missing: nothing tells the person that what is in the editor is a draft, whether it compiles,
and which version they hear; and nothing proves the draft is never compiled into the song on reopen.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What counts as "compiles"? → A: The draft parses and compiles with no error diagnostics (warnings and notes are
  allowed), using the default compile options; the check is read-only and its result is never stored.
- Q: Which problem is "the first" when there are several? → A: The error with the lowest line, then column; only errors
  count.
- Q: Is the report also printed by the workspace command line's open command? → A: No. This feature provides the report
  and the reopen proof; the studio shows it (GUI split). A command-line line would be a separate change.
- Q: Does the check compile the draft against the accepted song (for locked tracks)? → A: No. It compiles the draft text
  alone; lock checks belong to the person's later compile-and-accept, which is unchanged.

### Session 2026-12-31

Taken from what the first implementation (branch of 24 December, never on main) learned, and from the base of this build.

- Q: Is a saved text an unsaved draft when it says the same as the plan the version was compiled from? → A: No. The studio
  keeps the editor text in every checkpoint, so without this rule every applied plan would be called unsaved at the next
  opening. The two are compared by content, not by their characters.
- Q: Where does the studio say it? → A: In one notice of the notice area (the banner under the header; a warning for a
  broken or unreadable draft, information for one that compiles). A window without a notice area adds the sentence to the
  status line. The studio part belongs to this feature now; there is no split.
- Q: When is the report made? → A: Before the session writes its own start checkpoint. That checkpoint is the newest one
  afterwards and no longer holds an unreadable draft, so a later look would find nothing to say.
- Q: What does the editor show after a switch of branch? → A: The draft of the branch that is shown now. Until now the
  other branch's text stayed in the editor and the next keystroke stored it over this branch's draft. In a read-only song,
  text that was typed and is kept nowhere stays in the editor.
- Q: What becomes of the notice of an unreadable draft at a switch of branch? → A: It belongs to its branch: it ends at the switch and is
  said again when that branch is shown, without the version heard, until the person dismisses it. Dismissed, it stays away for this session
- Q: What if the branch chosen is the one in front already? → A: Then nothing is switched and nothing is said again
- Q: What does the notice say when the editor keeps a typed text (read-only song)? → A: That the branch has an unsaved draft and that the
  editor keeps the typed text. It doesn't say that the draft was restored
- Q: Which version is named when the newest one is damaged and an older one is shown? → A: The version that is shown.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reopened draft is labelled as a draft (Priority: P1)

A musician was editing the song text when the studio closed. The text had an error. On reopening, the studio tells them
an unsaved draft was restored, that it does not compile (with the first problem's line and message), and that the song
they hear is the last accepted version, named by its number.

**Why this priority**: it is the acceptance; without the label the musician cannot tell draft from song.

**Independent Test**: store an accepted version, checkpoint a draft with a syntax error, reopen, and read the reopen
report: kind "broken", first problem on the right line, accepted version named.

**Acceptance Scenarios**:

1. **Given** an accepted version #3 and a checkpointed draft with an error on line 4, **When** the workspace is reopened,
   **Then** the report says the draft is broken, names line 4 and the problem, and names version #3 as the song heard.
2. **Given** a checkpointed draft that compiles, **When** reopened, **Then** the report says an unsaved draft that
   compiles was restored and is not yet accepted; the song heard is still the accepted version.
3. **Given** a checkpoint whose stored draft cannot be read, **When** reopened, **Then** the report says the draft could
   not be read and was not restored, and the accepted version opens.
4. **Given** a saved text that says the same as the accepted version's plan, or a blank one, **When** reopened, **Then**
   it is not called an unsaved draft.
5. **Given** no draft, **When** reopened, **Then** no draft line appears (unchanged from today).
6. **Given** two branches with their own drafts, **When** the person switches from one to the other, **Then** the editor
   shows the draft of the branch switched to, and both drafts are still stored.

---

### User Story 2 - The audible song is the last accepted version (Priority: P1)

Whatever the draft holds, the song that plays, exports and shows in the roll after reopening is the last accepted version,
byte for byte, and reopening writes no new version.

**Why this priority**: the named failure is "the broken draft plays as the song".

**Independent Test**: after reopen, the song the studio opens equals the accepted version's song exactly, and the
version history has the same length as before.

**Acceptance Scenarios**:

1. **Given** the broken draft above, **When** reopened, **Then** the opened song equals version #3 byte for byte and no
   version was added.
2. **Given** a draft that compiles, **When** reopened, **Then** the opened song is still version #3 (the draft becomes the
   song only when the person compiles and accepts it, as today).

### Edge Cases

- A draft larger than the draft limit is refused when written (unchanged); reopen never meets one.
- A read-only reopen (another instance holds the project) shows the same report and writes nothing.
- A draft on another branch is reported only when that branch is opened or switched to.
- The notice of a broken or compiling draft goes when the song has a newer version, because it names the older one. The
  notice of an unreadable draft stays until the person dismisses it, also with a newer version; at a switch of branch it goes and comes back
  with its own branch.
- A draft whose stored bytes are damaged keeps the song from opening today; that is MG-4743, not this feature.
- A song with no accepted version yet (only the first empty version) names that version as the song heard.
- Stored workspaces written before this feature open unchanged; no field is added to any stored record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On reopen, a report, shown by the studio, MUST give the restored draft's state: `none`, `compiles`, `broken` or `unreadable`.
- **FR-002**: For `broken`, the report MUST name the first error (lowest line, then column; errors only) by line and
  message. `compiles` means no error diagnostic from parsing and compiling the draft text alone with default options.
- **FR-003**: The report MUST name the accepted version that is the song heard (its sequence number).
- **FR-004**: Reopen MUST open the accepted head as the song; the draft MUST NOT be compiled into the song, played,
  exported or committed by reopening.
- **FR-005**: Reopen MUST add no version and change no stored record (checking the draft only reads it).
- **FR-006**: The report MUST be plain sentences with no file paths, and MUST make no network or provider call.
- **FR-007**: Workspaces without a draft MUST open exactly as today.
- **FR-008**: A blank draft, and one that says the same as the plan of the version shown, MUST be reported as `none`.
- **FR-009**: The studio MUST show the report's sentence once per opening and once per switch to another branch, and MUST NOT
  replace another opening message with it. A notice MUST NOT stay when another branch is shown, and MUST NOT say that a draft was
  restored to the editor when the editor kept a typed text. Choosing the branch in front MUST NOT say anything again.
- **FR-010**: After a switch of branch the editor MUST hold the draft of the branch shown; no draft of either branch may be
  overwritten by the other's text.
- **FR-011**: A draft whose stored bytes are damaged MUST be reported as `unreadable` with its record, and a check of the saved drafts that
  fails for another reason MUST be said with that reason; neither blocks the opening or the switch.

### Key Entities

- **Draft reopen report**: state (none, compiles, broken, unreadable), first problem (line, message) when broken, the
  accepted version's id and sequence, and one plain sentence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted reopen, the report state is `broken` and names the planted line (1 of 1).
- **SC-002**: The opened song equals the accepted version's song byte for byte (hash equal) in all four planted cases.
- **SC-003**: Version count before and after reopen is equal in all four cases.
- **SC-004**: 0 network or provider calls during reopen (none is reachable from the code path).
- **SC-005**: In the window, a broken draft gives exactly one notice with the report's sentence, an applied plan gives none,
  and after switching there and back both branches still hold their own draft text. An unreadable draft of one branch gives no open
  notice while the other branch is shown, and exactly one after switching back.

## Assumptions

- The draft is the song-text editor draft (draft key `mgl.source`); other draft keys (composer session record, view)
  are not songs and are not reported here.
- The editor's own line under the text ("Editor text: draft (not compiled)") exists already and stays as it is.
- A draft branch (a branch of kind draft, for example one left by an interrupted run) is not a draft in this sense:
  it holds accepted versions of its own and opens as itself; it is not covered here.
- Both song kinds: this applies to workspace songs only; a classic `.mgproj` file has no checkpoint draft.
