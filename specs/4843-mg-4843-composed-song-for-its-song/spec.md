# Feature Specification: A composed song goes only into the song it was made for

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4843: "Generate > Compose remembers song, folder, branch and version at the start; if one differs at the end, the result is kept with 'Use the composed song' and names the song it was made for."

## Today's fault

Compose runs while the person goes on working. When it ends, its song replaces whatever is open at that moment. If the person has opened another song folder, another project or a new song, or has switched the branch, the composed song becomes a new version of the wrong song. An open project is replaced without the question about unsaved changes that every other way asks. The status line says only "Compose done".

## Clarifications

### Session 2026-12-25

- Q: Does an edit of the same song count as a difference? → A: Yes, it is another version (lead, 12-25).
- Q: Are the four compared again when the person presses "Use the composed song"? → A: No; the person decides, with the open song in view (reversible default).
- Q: How does the classic layout offer a kept song? → A: Generate > "Use the composed song", present in both layouts and on only while a song is kept (reversible default).
- Q: Is a project that was only saved under a name another song? → A: No; the music and its version are the same.

### Session 2026-12-27

- Q: What happens when a Compose ends while an AI session works on the open song and nothing else changed? → A: The composed song is kept, because a new song would stop the session (MG-4749) and its later requests; the reason names the session (lead's order of 2026-12-27).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song that is open stays as it is (Priority: P1)

A musician starts Compose, opens another song and works on it. The composed song does not touch it.

**Why this priority**: music in the wrong song is damage that the person may notice only much later.

**Independent Test**: hold a Compose, change what is open, let it end; the open song and every stored song are unchanged.

**Acceptance Scenarios**:

1. **Given** a running Compose started in song folder A, **When** the person opens folder B and the Compose ends, **Then** B and A have no new version.
2. **Given** a running Compose, **When** the person opens another project file, **Then** that project stays open, with its file name and its unsaved state.
3. **Given** a running Compose, **When** the person chooses File > New, **Then** the new song stays as it is.
4. **Given** a running Compose started on one branch, **When** the person switches to another branch, **Then** neither branch gets a new version.
5. **Given** a running Compose, **When** the person edits the open song, **Then** the edit stays and the composed song is not put in its place.
6. **Given** a running Compose and an AI session that was started on the same song meanwhile, **When** the Compose ends before the session, **Then** the open song stays, the session goes on, and the composed song is kept.

---

### User Story 2 - The composed song is not lost (Priority: P1)

The musician learns that the song is ready, which song it was made for and why it is not in place, and puts it in place when wanted.

**Why this priority**: the song took time and may have been paid for.

**Independent Test**: after each scenario of story 1 the kept song can be used, and nothing is composed or sent again.

**Acceptance Scenarios**:

1. **Given** a kept song, **When** the person looks at the notice, **Then** it names the song it was made for and what changed, and offers "Use the composed song".
2. **Given** the classic layout, which has no notices, **When** a song is kept, **Then** the status line says so and Generate > "Use the composed song" puts it in place.
3. **Given** a kept song and an open project with unsaved changes, **When** the person chooses "Use the composed song", **Then** the usual question (Save, Discard, Cancel) comes first, and Cancel leaves both the project and the kept song.
4. **Given** the kept song was used, **When** the person looks at the menu, **Then** "Use the composed song" is off.

---

### User Story 3 - Nothing changes when nothing changed (Priority: P2)

**Why this priority**: this is the usual case and must stay one step.

**Independent Test**: Compose without a change in between puts the song in place as before.

**Acceptance Scenarios**:

1. **Given** a running Compose, **When** nothing else happens, **Then** its song takes the place of the open song and the status line says "Compose done".
2. **Given** a project, **When** the person only saves it under a name while Compose runs, **Then** the song is put in place: it is the same song.

### Edge Cases

- Two Compose jobs of the same song: the first one that ends is put in place. The second finds a changed song and is kept.
- An edit that is undone again: the version differs, so the song is kept. The person can use it with one step.
- An edit that still waits to be stored when Compose starts belongs to the version at the start.
- The same song is closed and opened again meanwhile, also read-only: what happened in between is not known, so the composed song is kept. The text says that the song was opened again, not that another song is open.
- "Use the composed song" while an AI session still runs: it is the person's decision; the session is then stopped and says so (MG-4749).
- A song that is kept because of a lock (MG-3935) follows the same rules, now also in the classic layout.
- A kept song is replaced by the next kept one, as today; a paid plan then stays available (MG-4802).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Compose MUST remember, at its start, which song is open, its folder, its branch and its version, for offline Compose, Compose with Claude, with a local model and from a kept plan.
- **FR-002**: At its end the composed song MUST be put in place only if all four are the same.
- **FR-003**: Otherwise the studio MUST leave every open and stored song unchanged and keep the composed song.
- **FR-004**: The notice and the status line MUST name the song it was made for and say which of these happened: another song is open, another branch is open, the same song was closed and opened again, the song was changed, or an AI session works on it (FR-009).
- **FR-005**: "Use the composed song" MUST put the kept song in place without composing or sending again. It is the person's decision, so the four are not compared again.
- **FR-006**: When it would take the place of another project with unsaved changes, the question of the other ways (Save, Discard, Cancel) MUST come first.
- **FR-007**: In the classic layout a composed song that is not put in place, also because of a lock, MUST be kept, and Generate > "Use the composed song" MUST offer it in both layouts.
- **FR-008**: That menu entry MUST be on only while a song is kept.
- **FR-009**: While an AI session works on the open song, a composed song MUST be kept also when all four are the same. The notice and the status line MUST then say that a new song would stop the session.

### Key Entities

- **Place of a Compose**: song, folder, branch and version at its start, and the title for the text.
- **Kept song**: the last composed song that is not in place.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all six cases of story 1 the number of versions of every song and the music shown stay the same.
- **SC-002**: In all six cases the kept song can be put in place with one action, with 0 further jobs and 0 requests.
- **SC-003**: Without a change in between, Compose needs as many steps as before.
- **SC-004**: With today's behaviour planted back, the tests of SC-001 fail.

## Assumptions

- A kept song lives until the next composed song is kept or put in place, it is used, or the studio closes, as in MG-3935. Keeping it over a restart is not part of this feature.
- Cancel of a Compose and closing the window stay as they are (MG-4441).
- The wording is a default that the owner may change.
- MG-4835 (Generate > Compose and the locks) has no spec of its own (lead, 2026-12-25). This item covers its lost song: a composed song that a lock refuses is kept and can be used later, in the classic window too. MG-4883 checks the locks before the request.
