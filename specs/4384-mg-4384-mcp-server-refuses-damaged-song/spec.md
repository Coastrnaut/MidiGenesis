# Feature Specification: MG-4384 the MCP server refuses to write into a damaged song

**Feature Branch**: `spec/mg-4384-mcp-damaged-song`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4384 (reserved by the lead 2026-12-23 from reader W, rechecks/read-w-studio.md, product fault 1; lost work,
present on main c5a5429958). "midigenesis_ws_mcp (src/cli_ws/mcp_main.cpp:151-166) with --grant-propose or --grant-merge
stores versions in a song that midigenesis_ws refuses. AC-1 same refusal, same code and words as midigenesis_ws, before
any tool can write; AC-2 reading tools still work and say it; AC-3 no byte of the song folder changes; plants."

## Background (the fault, by reading on c5a5429958)

`midigenesis_ws` checks a song's stored data before every write and refuses a damaged song with `ws.health.corrupt` and
fixed words that say what is safe and what to do. The MCP server for one stored song, `midigenesis_ws_mcp --workspace DIR`,
opens the song for writing when it is started with `--grant-propose` or `--grant-merge` (mcp_main.cpp:151-166) and never
runs that check. A client can then store proposals in, or merge into, a song that the command line refuses to touch.

## Clarifications

### Session 2026-12-23

Autonomous run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), lead
decisions that can be reversed, not owner approvals.

- Q: Should the server refuse to start when it is given a grant on a damaged song, or start and refuse only the writing
  tools? → A: It starts and refuses the writing tools; reading keeps working so the person can get the music out (AC-2).
  The grants are not given while the check fails.
- Q: Where does a refused writing tool show the code and the words? → A: In the tool's error reply, as the server's other
  refusals: an error result whose text starts with `ws.health.corrupt: ` (or the code found) followed by the words
  `midigenesis_ws` gives, and "Nothing was run."
- Q: What does the start-up line say then? → A: `read-only (saving stopped: CODE: words)` in place of `writer, proposals
  granted` or `writer`; with an undamaged song it is unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A damaged song is not written through MCP (Priority: P1)

A person starts the MCP server on a song whose stored data is damaged and grants proposals (or a merge) so that an AI
client can work on it. The server tells the person and the client that the song is damaged and that saving is stopped,
with the same code and words as `midigenesis_ws`, and no tool stores anything in the song.

**Why this priority**: writing into a damaged song can bury the last intact versions under new ones; the command line
already refuses, so MCP is the one way in left open.

**Independent Test**: plant one changed byte in a stored object of a song; start the real server with `--grant-propose`
(and, separately, `--grant-merge main`); call a writing tool; the song folder's files are byte-identical afterwards.

**Acceptance Scenarios**:

1. **Given** a song whose stored data fails its integrity check, **When** the server is started with `--grant-propose`
   and a client calls `song.propose`, **Then** the call is refused with `ws.health.corrupt` and the same words that
   `midigenesis_ws command` gives for the same song, and no version is stored.
2. **Given** the same song, **When** the server is started with `--grant-merge main` and a client calls `song.merge` or
   `song.promote`, **Then** the call is refused in the same way and nothing is merged.
3. **Given** the same song, **When** the server starts with either grant, **Then** its start-up line on the error stream
   names the code and words and says that the song is open read-only.
4. **Given** a build without the check (the planted fault), **When** the test runs, **Then** it fails.

---

### User Story 2 - Reading still works and says so (Priority: P1)

The person can still read the damaged song through MCP to get the music out: its information, notes, history and an export
of an intact version, and the information reply says that the song is damaged and open read-only.

**Why this priority**: the refusal must not also take away the way to rescue the music; `midigenesis_ws` keeps reading
open for the same reason.

**Independent Test**: on the same planted song with a grant, `song.info`, `song.read` and `song.history` answer as without
damage, `song.info` names the damage, and `song.export` is not refused by the damage check.

**Acceptance Scenarios**:

1. **Given** the damaged song and the server started with a grant, **When** a client calls `song.info`, **Then** the reply
   is as usual and also carries the code, the words and that the song is open read-only.
2. **Given** the same, **When** a client calls `song.read` and `song.history`, **Then** each answers as it does without
   the grant; and `song.export` is not refused by the damage check.
3. **Given** an undamaged song, **When** the server is started with either grant, **Then** writing works as before and no
   damage is named.

### Edge Cases

- No grant at all (read-only server): unchanged; reading works as before. `song.info` names the damage there too.
- The song is held by another session: the existing `ws.cli.in_use` refusal at start comes first, unchanged.
- The check itself cannot run (the store cannot be read for it): the server treats it as `midigenesis_ws` does (saving is
  stopped with `ws.health.integrity_unknown`); reading goes on where it can.
- A song that becomes damaged while the server runs: each writing tool rechecks before it writes, as each `midigenesis_ws`
  command does, and refuses from then on.
- The history check of MG-4050: once MG-4050 is merged, its history problems are part of the same check and refuse in the
  same way; on main before it, only the integrity check applies.
- Low free space: refused as `midigenesis_ws` refuses it (`ws.health.low_space`), with its words.
- A damaged song that passes a later check (repaired outside the server): writing works again from that check on, as each
  `midigenesis_ws` command checks afresh.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When started with `--grant-propose` or `--grant-merge`, the server MUST run the same check of the song's
  stored data that `midigenesis_ws` runs before a write, once at start, before any tool can be called.
- **FR-002**: When that check fails, the server MUST still start, and every tool that would write to the song
  (`song.propose`, `song.compose_draft`, `song.merge`, `song.promote` and any other tool of the write class) MUST be
  refused with an error reply whose text is the code and the words that `midigenesis_ws` gives for the same song, then
  "Nothing was run."; nothing is stored, merged or deleted.
- **FR-003**: Each writing tool MUST recheck before it writes, so that damage found after start refuses from then on.
- **FR-004**: Reading tools (`song.info`, `song.read`, `song.history`, `song.export` and the other read-class tools) MUST
  keep working on a damaged song with or without a grant.
- **FR-005**: `song.info` (with or without a grant) and, with a grant, the server's start-up line on the error stream MUST
  say, when the check fails, the code, the words and that the song is open read-only (start-up line: `read-only (saving
  stopped: CODE: words)`); with an undamaged song they say nothing new.
- **FR-006**: The server MUST NOT change any byte of the song's database file when the check fails; the project lock and
  the database's journal side files behave as today.
- **FR-007**: An undamaged song MUST behave exactly as before with either grant.
- **FR-008**: The words MUST be exactly those `midigenesis_ws` gives: the check's fixed words and, for damage, the first
  problem line, the count and the ways out (MG-4050), where a damaged stored object is named by the version that uses
  it, its date and the part (MG-4114). No raw stored bytes and no note content appear in them.

### Key Entities

- **Damage state of the opened song**: the result of the check (ok, problems, unknown, low space) with its code and words;
  held by the server for its lifetime and renewed before each write.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a planted damaged song, 0 versions, merges or other stored changes are made through MCP with either grant
  (today at least 1).
- **SC-002**: In 2 of 2 grants the refusal has the same code and the same words as a writing `midigenesis_ws` command
  (the tests use `merge --apply`) on that song.
- **SC-003**: 3 of 3 reading tools (`song.info`, `song.read`, `song.history`) answer on the damaged song, `song.info`
  names the damage, and `song.export` is not refused by the damage check.
- **SC-004**: The song's database file is byte-identical before and after each damaged run.
- **SC-005**: Each acceptance scenario except US2 scenario 3, which is the control, has a test on the person's way (the real server process over its standard streams)
  that fails when its fault is planted back (no check at start; no recheck before a write; reading refused).

## Assumptions

- The check is the one `midigenesis_ws` uses before a write (integrity, free space, and from MG-4050 on the history); this
  feature adds no new check and changes no words.
- Planted faults are patch files under spec-handover, applied for a planted run and reverted afterwards; no switch in
  product code.
- The studio window's own check (MG-4049) and the version words beside a hash (MG-4114) are separate.
- Tests start the real server with made-up songs in temporary folders; no provider and no network.
