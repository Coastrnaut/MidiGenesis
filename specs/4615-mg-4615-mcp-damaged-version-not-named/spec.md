# Feature Specification: The MCP client is not told a damaged version's names

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4615 (T1 privacy, MCP; decision 446, dialogue B; research R162). "Damage to a non-head object passes the private and
head checks, and the song tools then name the damaged version's parts, which MG-4114 amendment 001 forbids." Proof asked: a planted
non-head damage case.

## Words

- **Damage**: a stored object that fails its hash or cannot be read (`ws::isDamageCode`).
- **Head object**: the newest version of a branch. **Non-head object**: any other stored version a tool reads, such as the merge base of
  `song.merge` or an older revision.
- **Damage context**: the words MG-4114 adds to a damage error: the newest version that uses the object, its date, its names and part
  (`ws::withDamageContext`).
- **The private and head checks**: the MCP server's private-marks refusal before every song tool (src/mcp/protocol/server.cpp:298-302,
  :345-352) and the host's check of every branch head (src/cli_ws/mcp_main.cpp:259-291).

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- Both checks read only branch heads, so damage to a non-head object passes them.
- Every song tool error goes through `named()` (src/mcp/tools/song_workspace_tools.cpp:45-48), which adds the damage context for a damage
  code. The merge path reads the merge base and answers its error through `named()` (:386-387).
- So an MCP client learns the damaged version's date, names and part, and the code and hash.
- MG-4114 amendment 001 (specs/4114-mg-4114-damage-names-version-and-date/amendments/001.md): while a version cannot be read, the client is
  told nothing about the damage (no code, no hash, no version, no name), because unreadable marks count as private (MG-4303); the
  server's own log names the damage.

## Clarifications

### Session 2026-12-24

Lead decisions, reversible.

- Q: What does the client get for damage found by a tool? → A: The same answer as the amendment's started-confirmed case: `private.refused`
  with its existing text (`privateAnswer()`, server.cpp:306-314), nothing more. WAITING FOR OWNER: this is MCP tool text in a new path
  (the brief's rule); the text itself is unchanged.
- Q: Where does the person learn what is damaged? → A: The server's log (standard error) names the damage with the code, the hash and the
  MG-4114 words, as the amendment says for the other cases.
- Q: Which tools? → A: Every song workspace tool that answers through `named()` (16 call sites at the copy's commit), for any damage a tool
  meets (non-head objects, and head damage that the checks did not catch), so no path is left.
- Q: Does it depend on how the server was started? → A: No. It holds for every song-bound server, with or without
  `--send-rights-confirmed`, since damage hides the marks either way.
- Q: How does this sit with MG-4114 amendment 001? → A: (Reader T1R, 2026-12-24.) Damage the checks find before a tool runs keeps the
  amendment's answers unchanged: a server started with `--send-rights-confirmed` on a damaged head answers `private.refused`, and head
  damage that comes while the server runs is refused by the host's head check with `send.rights_unconfirmed` and its words
  (src/cli_ws/mcp_main.cpp:259-291). This feature covers only damage found inside a tool after those checks passed; its answer is
  `private.refused`, as the amendment's rule "the client is told nothing about the damage" asks.
- Q: How often is a damage logged? → A: Each damaged object once per server run, at the first request refused because of it (the
  amendment's "at each request it refuses because of new damage"); later requests refused for the same object log one line with the
  tool and the code only.
- Q: Do the command line and the studio change? → A: No (amendment: unchanged).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A client learns nothing from damage (Priority: P1)

An MCP client calls `song.merge` on a song whose merge base is damaged. Today the error names that version's date, names and part. With
this feature the client gets `private.refused` only, and the person reads the damage in the server's log.

**Why this priority**: private names reach an outside client (T1).

**Independent Test**: plant damage in a non-head stored version of a test song, run the MCP server with scripted calls, read the answers
and the log.

**Acceptance Scenarios**:

1. **Given** a song whose merge base object is damaged, **When** the client calls `song.merge`, **Then** the answer is `private.refused`
   with its standard text and holds no damage code, hash, version id, date or name.
2. **Given** the same server, **When** the call is refused, **Then** its log names the damage with the code, hash and MG-4114 words.
3. **Given** an older revision is damaged and a tool reads it, **When** the client calls that tool, **Then** the same as 1 holds.
4. **Given** a song with no damage, **When** the same tools run, **Then** the answers are unchanged.
5. **Given** a tool error that is not damage (stale revision, lock), **When** it is answered, **Then** it is unchanged.

### Edge Cases

- Damage met during a write (a staged change whose stored version was unreadable, :386): refused the same way, nothing written.
- Several damaged objects: the log names each once; the client answer is one refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song workspace tool error with a damage code MUST be answered to the MCP client as `private.refused` with its existing
  text, with no code, hash, version, date, name or part of the damage. (MCP tool text: WAITING FOR OWNER; the yes is recorded in an
  "Owner decisions" section at the end of this spec.md, with date, time in EST, the owner's words verbatim and the relaying session,
  and named in the ledger notes; until then nothing of this feature is built.)
- **FR-002**: The server log MUST name each damaged object once per server run with the code, the hash and the MG-4114 words
  (Clarifications), and nothing else of the withheld error or the call (no tool arguments, no song or answer text); the log goes to
  standard error only, never to the client.
- **FR-003**: Errors that are not damage MUST be answered as today.
- **FR-004**: The command line and the studio MUST be unchanged.
- **FR-005**: A test MUST plant damage in a non-head object (merge base, and an older revision) and check the answer and the log. Its
  slots are added to tests/cli/ws_provider/test_mg4114_damage_cli.cpp beside `backlog.mg_4114.*`.
- **FR-006**: The answer to a refused call MUST NOT be resent or retried by the server, and no other tool runs in its place.

### Key Entities

- **Tool error**: code and message; damage codes are a fixed set.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted cases, 0 answers to the client hold the damaged version's id, date, names or part (today every one does).
- **SC-002**: 100% of the planted cases are named in the log.
- **SC-003**: The planted fault (the tools answer the damage error as before, damage context in the text and `withheld` left empty)
  turns exactly the FR-005 test's new slots red, which read the tool text the client gets, and no other test. A second plant (the log
  line also prints the tool's arguments) turns the log check of tasks T004 red. Each CTest log is kept outside the repository
  (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4615-<plant>.log). (Reader T1R, 2026-12-24, after research R171/R172: a plant that
  only adds the context while `withheld` is set would still be answered `private.refused` and catch nothing.)

## Assumptions

- The audit record of the refused call records the decision as for other private refusals.
- Depends on MG-4114 and MG-4303.
- The MCP server sends nothing to an AI itself and stores no AI reply text; this feature changes only the answer to the client and the
  server's own log.
