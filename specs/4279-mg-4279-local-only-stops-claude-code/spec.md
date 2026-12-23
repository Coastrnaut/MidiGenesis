# Feature Specification: "Local only" stops Claude Code (MG-4279)

**Feature Branch**: `fix/mg-4279-local-only-claude-code`, on top of MG-4227 layer 2 (`fix/mg-4227-layer2-reader`)
**Created**: 2026-12-23
**Status**: Draft
**Input**: Privacy fault found by research on 23 December 2026 and checked on main at 496b67fb6a. The Models panel offers three
network modes: Offline, "Local only (this machine)" and "Approved remote". With "Local only" every remote provider is refused, as the
documentation promises. Claude Code is not: its check looks at Offline only. So a person who chose "Local only" can still send a
song's text to Anthropic through Claude Code, by a single send, a batch, the Run page or a usage reading. Lead decision: with "Local
only" chosen, every Claude Code route of the studio is refused by name before anything starts, and running ones stop as with
Offline. With nothing chosen it stays as it is (MG-4110).

## Clarifications

### Session 2026-12-23

No question was put to the person. The lead decided the behaviour; the rest are the agent's reversible defaults.

- Q: Which code does the refusal carry? → A: `net.local_only`, the code the studio's other remote providers already give in this mode.
- Q: Is looking for the program ("Find Claude Code") refused too? → A: Yes, as with Offline: looking for it starts it.
- Q: The studio stores "Local only" by itself when the person accepts a model on this computer while the mode is Offline or was never
  chosen. Does that count as the person's choice? → A: Yes. The settings hold one mode and do not say who stored it; the person chose
  a model that works on this computer only. The refusal says how to use Claude Code again.
- Q: What about a batch of Claude Code songs started from the command line? → A: Unchanged; it has no studio and no such check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing starts while "Local only" is chosen (Priority: P1)

The person chose "Local only" in the Models panel. Whatever they press that would use Claude Code, no program starts and nothing is
sent. The message names the reason ("Local only") and says which mode to choose to use Claude Code.

**Why this priority**: the text of a song leaves the computer although the person chose that it must not.

**Independent Test**: offscreen studio window with a stand-in for Claude Code that counts its starts; "Local only" is stored; each
route is used once; the count stays 0.

**Acceptance Scenarios**:

1. **Given** "Local only" is stored, **When** the person asks for a single send, **Then** it is refused before the preview with the
   reason "Local only" and 0 starts.
2. **Given** a preview made under "Approved remote", **When** "Local only" is chosen and the person presses Send, **Then** it is
   refused before the consent question and the usage reading, with 0 starts.
3. **Given** "Local only" is stored, **When** a batch is planned or resumed in the Ask view, or started on the Run page, **Then** it is
   refused with the same reason, no song is marked failed, and 0 programs start.
4. **Given** "Local only" is stored, **When** the usage is read or Claude Code is looked for, **Then** it is refused with 0 starts.

---

### User Story 2 - Choosing "Local only" stops what is running (Priority: P1)

A single send, a song of a batch or a usage reading is running. The person chooses "Local only", in this window or in another one. The
running program is ended as Offline ends it: a complete answer is kept, an incomplete one is reported as possibly charged, a batch
pauses, and nothing is sent again by itself.

**Why this priority**: a running program can send more after the person has withdrawn it.

**Independent Test**: the stand-in writes a complete or a cut-off answer and hangs; "Local only" is stored by this window or straight
into the settings file; the program must end long before its own time limit.

**Acceptance Scenarios**:

1. **Given** a send is running with a cut-off answer, **When** "Local only" is stored, **Then** the program is ended, the result names
   "Local only" and says that it may be charged, and there is 1 start.
2. **Given** a send is running and its answer is complete, **When** "Local only" is stored, **Then** the answer is the result.
3. **Given** a batch is running, **When** "Local only" is stored, **Then** it is paused; the song that was stopped is uncertain and
   Rerun asks first; the songs not yet sent are not marked failed.
4. **Given** a usage reading is running, **When** "Local only" is stored, **Then** it is ended, says that it may be charged, and does
   not count as a failed reading of the login.

---

### User Story 3 - Nobody else is cut off (Priority: P1)

A person who never chose a network mode, or who chose "Approved remote", uses Claude Code as before. A model on this computer works
under "Local only" as before.

**Why this priority**: an update must not silently take a working route away (MG-4110 AC-3).

**Independent Test**: the same stand-in with no stored mode and with "Approved remote": a preview is made and a send starts once.

**Acceptance Scenarios**:

1. **Given** no mode is stored, **When** the person prepares a send, **Then** it works and the notes of MG-4110 are shown.
2. **Given** "Approved remote" is stored, **When** the person prepares a send, **Then** it works.
3. **Given** a batch started from the command line, **When** "Local only" is stored in the studio, **Then** the batch goes on as today.

### Edge Cases

- The mode is changed from Offline to "Local only": Claude Code stays refused; the message changes to name "Local only".
- The settings cannot be read: treated as Offline (MG-4227), not as "Local only".
- "Local only" is stored between Send and the start of the program: nothing starts and nothing is counted.
- The studio itself stores "Local only" when the person accepts a model on this computer while the mode is Offline or was never
  chosen. That counts as the person's choice of "Local only"; the refusal then says how to use Claude Code.
- A damaged stored mode counts as Offline, as everywhere else.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While the stored mode is "Local only", the studio MUST refuse, before any program starts, every use of Claude Code: the
  preparation of a send, Send of an earlier preview, the panel verbs, the Ask view's plan, start and resume, the Run page's start,
  every later song of a batch, the usage reading, and looking for the program.
- **FR-002**: The refusal MUST carry the code other remote providers give in this mode (`net.local_only`), name "Local only", say that
  nothing was sent, and say that "Approved remote" in Models > Network mode allows Claude Code. The Offline refusal MUST no longer
  advise "Local only" for Claude Code.
- **FR-003**: When "Local only" is stored while Claude Code runs, by this window or another one, the running program MUST be stopped by
  the rules MG-4227 sets for Offline (its FR-006, FR-008 and FR-010), with `net.local_only` as the code and the reason in words.
- **FR-004**: With no stored mode, and with "Approved remote" stored, Claude Code MUST work as before. Settings that cannot be read
  keep counting as Offline.
- **FR-005**: Claude Code batches started from the command line, and requests to a model on this computer, MUST NOT change.
- **FR-006**: The user guide MUST say in plain words that "Local only" also stops Claude Code.
- **FR-007**: Checks MUST use the stand-in program only, never the real one, and no network. A planted fault that restores the check
  that looks at Offline only MUST be caught.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With "Local only" stored, each use named in FR-001 ends with 0 program starts and the reason "Local only" (each 1 of 1).
- **SC-002**: A running send, batch song and usage reading each end within 10 seconds of "Local only", with 1 start and nothing sent
  again (each 1 of 1).
- **SC-003**: A complete answer that had arrived is kept (1 of 1).
- **SC-004**: With no stored mode and with "Approved remote", a send can be prepared (each 1 of 1).
- **SC-005**: The planted fault of FR-007 is caught (1 of 1).

## Assumptions

- A song that any other remote route refuses because of "Local only" pauses its batch by the same rule, as it does with Offline.
- MG-4227 layer 2 is in the branch; without it there is no rule for stopping a running program.
- "Chosen" means stored in the studio's settings, as in MG-4104 and MG-4110; the studio cannot tell who stored it.
- A stopped song or send cannot be proven free of charge, so it is reported as possibly charged.
