# Feature Specification: validate, health and the write guard report damage in the history graph

**Feature Branch**: `fix/studio-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4050 (re-check of MG-564, C:/GIT/MidiGenesis-tmp/rechecks/MG-564.md, G2). "AC-1: a changed base_revision in valid JSON is reported by validate and health, and the guard refuses writes [planted: verifyGraph not called]." Lead 2026-12-22: a song that opens and saves today must not be locked by a remark that is not damage; survey every song fixture and imported old format first; a refusing guard says what is wrong and how to get the music out (read-only, export, backup).

## Background (the fault, confirmed at fb5dd0b012)

The workspace has a full check of its history (the version graph and each version's commit record,
WorkspaceService::verifyGraph, service.cpp:1111), but only tests call it. `midigenesis_ws validate` (ws_cli.cpp
validate), `health` and the write guard of the writing commands (guardIntegrity, used by command, import, reimport,
reference, compose, merge and promote) read only the database's own integrity and the stored objects. A changed byte in
a version's commit record that keeps the JSON valid (for example one letter of `"base_revision"`) passes all three:
validate prints "no problems found", health says the song can be saved, and the writing commands write on top of it.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Does the write guard run the full history check (with every version's content and commit record) or only the cheap graph check? → A: The full check: the ledger's planted fault (a changed letter in a commit record) is found only by it. Its time on the surveyed songs is recorded in research.md (FR-003).
- Q: Does a history finding change the exit of `health`? → A: Yes, to exit 5, the same as any other integrity problem today (FR-002).
- Q: Which findings count as remarks rather than damage? → A: Only those the survey records on songs that open and save today; the list is fixed in research.md before the code and its test (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - validate and health name history damage (Priority: P1)

A person runs `midigenesis_ws validate DIR` and `health DIR` on a song whose history is damaged. Both name the damage
(what kind, which version or branch) beside the problems they already report, and end with the existing problem exit.

**Independent Test**: plant one changed letter of `"base_revision"` in a commit record; run both commands in process.

**Acceptance Scenarios**:

1. **Given** that song, **When** `validate DIR` runs, **Then** it ends with exit 5 and prints a `problem: history:` line
   naming `ws.graph.commit_record` and the version id; `--json` lists it in `problems`.
2. **Given** that song, **When** `health DIR` runs, **Then** integrity is `problems`, the history problem is listed,
   "can save" is `no` and it ends with exit 5.
3. **Given** a song without damage, **Then** both behave exactly as before (no history line, exit 0).

### User Story 2 - the write guard stops saving on history damage and says how to get the music out (Priority: P1)

A person runs a writing command (`command`, `import --into`, `merge --apply`, ...) on the damaged song. It is refused
before anything is written, with `ws.health.corrupt`, naming what is wrong and the ways out: the song still opens
read-only, an intact version can be exported, and a backup can be restored into a new folder.

**Independent Test**: the planted song; `command DIR --request` with a valid edit request, in process.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** a writing command runs, **Then** it is refused with `ws.health.corrupt`, the
   message names the history problem (code and version) and the three ways out, and the database file is byte-identical.
2. **Given** the same song, **When** `info`, `history` and `export --revision <an intact version>` run, **Then** they still
   work (read-only use is not blocked).
3. **Given** any song that opens and saves today (every song fixture, the imported old formats, songs with branches,
   merges, undo, named versions and promotions), **When** a writing command runs, **Then** it is not refused by this check.

### Edge Cases

- A finding that the survey shows on songs that open and save today is not damage: it is not reported as a problem and
  does not stop saving (the survey's result is recorded in research.md; if no such finding exists, every finding counts).
- The history cannot be read at all (the store refuses the read): `validate` and `health` report it as a problem with its
  code (`history: CODE: the history cannot be read ...`), never ok; saving stops as for an unknown integrity today
  (reader W, 2026-12-23: `health` dropped it).
- Several findings: all are listed by validate and health; the guard names the first and the count.
- A damaged song held by another session: health still reports the damage; the read-only cause is unchanged.
- The check takes time on a long history: validate and health always run it in full; the guard runs it once per writing
  command, before the first write.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `validate` MUST run the full history check (graph and commit records, with every version's content) and
  report each finding as a problem `history: <code> <subject>: <detail>`; with any finding it MUST end with exit 5.
- **FR-002**: `health` MUST run the same check, list each finding among its problems, set integrity to `problems`, refuse
  saving (`can save no`) and end with exit 5.
- **FR-003**: The write guard of every writing command that rechecks integrity today MUST also run the history check and
  refuse with `ws.health.corrupt` when it finds damage, before anything is written. This includes the `midigenesis_ws
  studio ...` commands, which open the song for writing through their own host: the check runs once when a command opens
  the song, never at each save, so saving does not get slower with every version (MG-4113). (Added 2026-12-23 after the
  independent reading: the studio commands were first left out as MG-4049, whose scope is the studio window.)
- **FR-004**: The refusal MUST name the first problem (database problems come first, then history; code, version or branch), the number of problems, and the
  ways to get the music out: the song opens read-only, an intact version can be exported, and a backup can be restored
  into a new folder (command line `restore`, studio File > Restore Backup as New Workspace).
- **FR-005**: A finding that the survey records on songs that open and save today MUST NOT be reported as a problem or
  stop saving; the survey covers every committed song fixture, the imported old formats, and the songs made by the
  existing history, branch, merge, undo, named-version and promotion checks.
- **FR-006**: Read-only commands (`info`, `history`, `export`, `check-archive`, `validate`, `health`) MUST NOT be blocked
  by a history finding.
- **FR-007**: Codes, exit values and texts for songs without history damage MUST stay as they are.
- **FR-008**: The checks MUST NOT write, repair or delete anything.

### Key Entities

- **History finding**: code (`ws.graph.*`), subject (a version or branch id), detail (ids and numbers only).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted changed letter is reported by validate and health (2 of 2) and stops 1 of 1 writing command;
  today 0 of 3.
- **SC-002**: 0 of the surveyed songs that open and save today are refused or reported by the new check.
- **SC-003**: The database file of the refused song is byte-identical before and after the refused command.
- **SC-004**: Each acceptance scenario has a command-line test that fails when the history check is not called
  (planted fault).

## Assumptions

- Open: the history check in the studio window. It goes in MG-4049's own check, at the merge (the lead, 2026-12-23): the
  off-thread check at opening adds ws::historyProblems after its integrity check, once, with no second check
  (C:/GIT/MidiGenesis-tmp/spec-handover/mg4050-window-history-check.patch, made against 59120f8df3). Until then the
  window does not run it. The version words beside a hash are MG-4114; the `midigenesis_ws studio` host is covered here
  (FR-003). Backup, whole-song export and restore that call a song
  with a damaged history "checked", and a way to go on with such a song, are MG-4347.
- The MCP server (`midigenesis_ws_mcp --grant-propose` or `--grant-merge`) opens a song for writing without the integrity
  or history check; that is older than this feature and is MG-4384, which refuses there with the same code and words.
- Record checks for the other tables (MG-564 G3) and per-record checksums (MG-2782) are out of scope.
- The history check itself (what counts as a finding) is not changed, except that survey findings on healthy songs are
  left out of the reports (FR-005).
