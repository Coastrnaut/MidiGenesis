# Feature Specification: MG-2057 The MCP score reader reads draft branches through the shared handler

**Feature Branch**: `feat/g019-evaluation` (folder `2057-mg-2057-evaluation-metric-catalog-and-calibration-system-par-20`)

**Created**: 2026-12-19

**Status**: Implemented (mcp.score_reader_draft and the mcp suite pass in slot-2)

**Input**: Ledger MG-2057 "evaluation: metric catalog and calibration, system: interact (part 2: MCP score reader [feature: read draft branches])". AC-2: The song route and the MCP server share handlers that can read a draft branch. Test `mcp.score_reader_draft` [fail: The MCP reader reads only main.]

## Clarifications

### Session 2026-12-19

- Q: Which grant and which actor does a draft read over MCP use? → A: The existing `score.read` grant (no new grant) and the MCP host's assistant actor, as every other shared command from MCP; the command-line route uses its own command-line actor. Reads never depend on the actor's write rights.
- Q: How is the command-line route exercised in the test, as a separate process or in process? → A: In process, through the same shared command entry point the command line calls (`snapshot.read` with the command-line actor), so the test stays Qt-free and offline; no studio binary is started.
- Q: Where does the `song.read` summary come from once the read goes through the shared handler? → A: From the score the shared handler returns (its canonical score), so summary and score text always describe the same version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant reads a draft branch over MCP (Priority: P1)

An assistant connected over MCP has proposed a change; the change sits on its own draft branch. The assistant (or the person
reviewing it) asks `song.read` for that draft branch and sees the draft version: its revision, revision token, plan state,
track summary and, on request, the full score. Main is not touched.

**Why this priority**: Without it an assistant cannot check its own candidate before the person reviews it; this is the
whole acceptance item.

**Independent Test**: Bind a song workspace with a main version and one draft branch whose content differs, call
`song.read` with the draft branch name and compare with main.

**Acceptance Scenarios**:

1. **Given** a song workspace with main and a draft branch holding a changed score, **When** `song.read` is called with
   `branch` set to the draft name, **Then** the answer names the draft branch, the draft head revision and its token, and
   its summary and score show the draft's notes, not main's.
2. **Given** the same workspace, **When** `song.read` is called with no branch, **Then** the answer is main's head, as before.
3. **Given** any read of a draft branch, **When** it completes, **Then** every branch head (main included) is unchanged.

---

### User Story 2 - The command-line song route and MCP give the same answer (Priority: P1)

The studio command line reads a branch through the shared workspace command `snapshot.read`. The MCP reader reads it
through the same shared handler, so both routes report the same revision, token, plan state and score for the same branch.

**Why this priority**: AC-2 asks that the routes share handlers; this is what makes the two answers agree by construction.

**Independent Test**: Read the draft branch through the shared command as the command line does and through MCP
`song.read`, and compare the fields.

**Acceptance Scenarios**:

1. **Given** a draft branch, **When** it is read through the shared `snapshot.read` command and through MCP `song.read`
   with `include_score`, **Then** the branch name, revision id, revision token, plan state and canonical score text are equal.
2. **Given** a branch name that does not exist, **When** it is read on both routes, **Then** both refuse it with the same
   error code and nothing is written.

### Edge Cases

- An unknown branch name: refused on both routes with the same error code; nothing is written.
- A read-only workspace: reading any branch still works (reads never write).
- A branch name with characters outside the existing branch-name pattern: refused by the tool's input schema, as before.
- `song.history` on a draft branch: already uses the shared `history.list` handler; it keeps listing that branch's versions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MCP `song.read` MUST read the named branch (default `main`) through the shared workspace command
  `snapshot.read`, the same handler the command-line route uses, run as the assistant actor of the MCP host, under the existing `score.read` grant (no new grant).
- **FR-002**: `song.read` MUST accept any existing branch name, including draft branches made for candidates, and answer with
  that branch's head version.
- **FR-003**: The fields of the `song.read` answer MUST stay as they are: `branch` (the branch name), `revision`,
  `revision_token`, `plan_state`, `summary`, and `score` (canonical score text) only when `include_score` is true.
- **FR-004**: For one branch, the branch name, revision id, revision token, plan state and canonical score text that `song.read` reports
  MUST equal those the shared `snapshot.read` command returns.
- **FR-005**: An unknown branch MUST be refused with the shared handler's error code on both routes, and no branch head or
  stored version may change.
- **FR-005a**: The `song.read` summary and optional score text MUST both be derived from the score the shared handler returns.
- **FR-006**: Reading MUST never write: no branch, revision, checkpoint or lock changes on any read, on any branch.
- **FR-007**: The test `mcp.score_reader_draft` MUST cover User Stories 1 and 2 and fail when the MCP reader returns main's
  content for a draft branch name.

### Key Entities

- **Song workspace branch**: a named line of versions (main, draft, alternative); its head is the newest version.
- **Snapshot**: the head version of one branch: revision id, revision token, plan state and score.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test, 100% of draft-branch reads over MCP return the draft's content (note count and pitches of the
  changed track), and 0 return main's.
- **SC-002**: For the draft branch and for main, all five compared fields (branch name, revision id, revision token, plan
  state, score text) are equal between the two routes.
- **SC-003**: An unknown branch gives the same error code on both routes, and every branch head is the same before and
  after all reads.
- **SC-004**: The existing MCP song-workspace check keeps passing unchanged.

## Assumptions

- "Song route" means the studio command line's access to the song workspace through the shared workspace command contract
  (MG-322), which `studio do snapshot.read` reaches.
- "MCP score reader" means the MCP `song.read` tool over the song workspace bound to the server; the session-based
  `score.*` tools read opened project files, which have no branches, and are out of scope.
- No new MCP tool, no new input field, no change to metrics, the CHART or any score content.
- Qt-free and offline, like the rest of the MCP song-workspace bridge.
