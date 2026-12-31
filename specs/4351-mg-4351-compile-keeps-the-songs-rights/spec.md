# Feature Specification: Applying a plan keeps the song's licence declarations, copyright line and AI mark (MG-4351)

**Feature Branch**: `spec/wave-a`
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4351 (rights): "Every compile of a plan builds the song's details anew and drops the licence declarations, the copyright line and the AI mark: after Apply in the plan editor, Load plan, studio plan apply and an accepted proposal. Nothing is said, and the next export carries none of them."

## The fault in this version

Read in the code, not reproduced.

- A compile makes a new song. Of the old song's details it takes over only the locks of bars and the note that the song was imported
  (`src/mgl/compiler.cpp:1486-1489`), and only when the old song is handed to it.
- Apply in the MGL editor, Load MGL plan and `studio plan apply` hand the old song over only when it has a lock (`src/orchestration/workbench.cpp:238`). Without a lock
  nothing of the old details stays. The composer's session does the same (`src/orchestration/session_locks.cpp:39-41`).
- An accepted plan proposal hands it over, but the three entries aren't among what is kept (`src/orchestration/state.cpp:593-606`,
  `src/orchestration/specialists/specialist_util.cpp:105-125`).
- So these entries of the song are gone after the next version: the licence declarations that a person wrote (`reference_licences`, MG-1637), the copyright line of an
  imported file or score (`licence`, MG-2120, MG-1533), and the AI mark of an imported file (`ai_provenance`).

The older version of the song in the History still has them. But nobody is told to look there, and every new version is made from the newest one.

## Clarifications

### Session 2026-12-23

Decided by the writer with the careful default.

- Q: A plan without locks replaces all the music. MG-4036 calls that a new song of the person's own. Do the entries stay even then? → A: Yes. It is the same song folder, and a statement about rights that is there too long is seen and
  can be corrected; one that disappears isn't seen. (The import note stays as MG-4036 decided.)
- Q: Is the person told? → A: No new message. Nothing changes for them, and the entries stand where they stand today.
- Q: What if the plan's result already has such an entry? → A: No plan writes one today. If one does, the song's own entry wins.
- Q: Do the entries stay in the session of the composer, which can write a wholly new song over the open one? → A: Yes, by the same rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The declarations stay when a plan is applied (Priority: P1)

A person used a loop pack and declared its licence for the song. They change the plan and apply it. The declaration is still there, and the next package names it.

**Why this priority**: a person who gives the song away relies on what they declared once.

**Independent Test**: a song with two declarations; apply a plan in each of the ways; list the declarations and export a package.

**Acceptance Scenarios**:

1. **Given** a song with two declarations and no lock, **When** a plan is applied in the MGL editor, loaded in the composer's workbench, applied with `studio plan apply`, or an AI's or offline plan proposal is accepted, **Then** both declarations are there, in the same order.
2. **Given** the same song with a locked track, **When** a plan is applied, **Then** the same.
3. **Given** scenario 1, **When** a package is exported, **Then** its list of reference licences is the same as before the plan.

---

### User Story 2 - The copyright line and the AI mark stay (Priority: P1)

A person imports a MIDI file with a copyright line and the mark that an AI helped. They apply a plan to it. The song still has the line and the mark.

**Why this priority**: a mark that disappears makes a false statement about the song.

**Independent Test**: import a file with both; apply a plan in each way; read the details of the song.

**Acceptance Scenarios**:

1. **Given** a song with a copyright line and an AI mark from an import, **When** a plan is applied in any of the ways, **Then** the new version has both, byte for byte.
2. **Given** that version, **When** the song is saved as a project file or exported as a package, **Then** the song data in it have both.

### Edge Cases

- The plan changes tempo or metre, so that it can't be compiled over the old song: the entries stay too.
- The entries can't be read (a declaration list from a later version): they stay as they are, unread.
- A song without any of the entries: the new version is byte for byte as today.
- A plan that is compiled without an open song (`midigenesis mgl compile`, a new song): there is nothing to keep.
- The person goes back to an older version, or makes a branch: that version's own entries hold, as today.
- The plan replaces all the music of an imported song: the entries stay too (see Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every step that makes a new version of a song from a plan MUST take over the song's licence declarations, copyright line and AI mark unchanged, with and without locks.
- **FR-002**: This MUST hold for Apply in the MGL editor, Load MGL plan, `studio plan apply`, an accepted plan proposal, the composer's session, the run of agents
  (`studio auto run`) and the plan tools of the MCP servers that write into a song.
- **FR-003**: A song without these entries MUST get the same version as today, byte for byte.
- **FR-004**: The entries MUST NOT reach a request to an AI, and MUST NOT change the question about send rights.
- **FR-005**: The step that gives a stored song a new plan MUST take the entries over itself, so that a later way of applying a plan can't forget them.
- **FR-006**: The user guide MUST say, where it describes applying a plan, that these entries stay. No page names them today.

### Key Entities

- **Rights entries of a song**: the list of licence declarations, the copyright line, the AI mark. Stored today; no new field.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every way of FR-002, with and without a lock, three of three entries are equal before and after.
- **SC-002**: The package exported after a plan lists the same declarations as the one exported before it.
- **SC-003**: All pinned songs and hashes of the tests stay as they are.

## Assumptions

- **No predecessor is needed.** The ledger row names MG-4320 and MG-4332; both are only an order:
  - MG-4320 writes the note "imported" into a plan's text. This feature takes entries from the open song and never reads them from a plan.
  - MG-4332 writes the copyright line into the exported MIDI file. Without it the line stays in the song, the project file and the package's song data, but not in
    the MIDI bytes, as before the plan. When MG-4332 is built, its test gets one more case: the export after an applied plan.
- Whether a song counts as imported after a plan stays as MG-4036 decided (FR-015 there).
- A score that is sent in whole through the workspace commands or MCP can still leave the entries out (`src/workspace/commands.cpp:91` keeps only the import note). That isn't a compile of a plan; it needs an id of its own.
