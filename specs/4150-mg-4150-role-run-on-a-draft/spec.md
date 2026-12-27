# Feature Specification: studio role run can work on a draft and says which version was read (MG-4150)

**Feature Branch**: `fix/album-job-faults` (no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4150 (re-check of MG-1955, report C:/GIT/MidiGenesis-tmp/rechecks/MG-1955.md, gap G1). The library can bind a role's
tools to a draft branch (MG-1955), but `studio role run` never passes a branch and never prints the branch and version it read
(src/mcp/studio/studio_roles.cpp:225 builds the tools without a binding; the answer names only `main_head`). Fault confirmed by
reading the code at fb5dd0b012.

## Clarifications

### Session 2026-12-22

- Q: Should a proposing role on a draft be refused, or run with a note? → A: Run with a note (reading a draft is useful to
  critics and proposers alike); the note is in `draft_note` and in the warnings, and no proposal can be staged.
- Q: What exact sentence does the note say? → A: "proposing is not possible on a draft: proposals are made against main's head,
  so this run on '<branch>' can stage none".
- Q: Which version does `read` name if the draft changes during the run? → A: the head when the tools were built (the library's
  guard then stops further tool calls); `read` never moves during a run.
- Q: Do tool events on main carry `read_from`? → A: No; only results that name the version they read carry it (draft runs, as the
  library notes them). Main runs are named by `read` in the answer.
- Q: What does `--branch alt-1` do for a song opened with `--input` (no project)? → A: Such a song has only main, so the branch is
  unknown and refused with `studio.usage.role_branch` (exit 2), before any provider call.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a role on a draft (Priority: P1)

A person has a song with a draft `alt-1` that holds one more track than main. They run `studio role run lead_composer --task ...
--branch alt-1 --provider mock:SCRIPT` and the role's song tools read the draft, not main.

**Why this priority**: today a role always reads main, silently; this is the fault.

**Independent Test**: on such a song, a mock provider that calls the song summary and the song read tools gets the draft in both
answers; each tool event names branch `alt-1` and the draft's version.

**Acceptance Scenarios**:

1. **Given** the song above, **When** the role is run with `--branch alt-1` and `--events`, **Then** the events of both song tools
   name `read_from` branch `alt-1` and the draft's head version.
2. **Given** the same run with the binding dropped (planted fault: the tools read main), **When** the test checks the events,
   **Then** the check rejects it.

### User Story 2 - The answer names what was read (Priority: P1)

Every run, main included, says in its answer which branch and which version the role read.

**Independent Test**: one run on main and one on `alt-1` (also with `--dry-run`); each answer has `read` with the branch and the
version id of that branch's head when the tools were built.

**Acceptance Scenarios**:

1. **Given** a run without `--branch`, **Then** `read` is `{"branch": "main", "revision": <main head>}` and everything else in the
   answer is as before.
2. **Given** a run with `--branch alt-1`, **Then** `read` names `alt-1` and its head.

### User Story 3 - An unknown branch is refused first (Priority: P2)

**Independent Test**: `--branch nowhere` exits 2 with `studio.usage.role_branch`; the mock provider was not called (its script's
replies are unused: no provider call, nothing staged).

**Acceptance Scenarios**:

1. **Given** a song without branch `nowhere`, **When** the role is run with `--branch nowhere`, **Then** it is refused with exit 2
   before any provider call and nothing is staged.

### User Story 4 - Proposing is not possible on a draft, said beforehand (Priority: P2)

A role that proposes changes (its profile says so: `proposes_changes` true in `studio role show`, for example the bass
specialist) cannot stage a proposal on a draft, because proposals are made
against main. The answer says so before anything is sent: also in a `--dry-run`, and as a warning of the real run.

**Independent Test**: `--dry-run --branch alt-1` of a proposing role has `draft_note` with the sentence and no provider call; the
same on main has no `draft_note`.

**Acceptance Scenarios**:

1. **Given** a proposing role and `--branch alt-1 --dry-run`, **Then** the answer has `draft_note` saying that proposing is not
   possible on a draft, and `provider_calls` is 0.
2. **Given** a role that never proposes, or a run on main, **Then** there is no `draft_note`.

### Edge Cases

- `--branch main` is the same as no `--branch` (no draft note, same tools).
- A song opened with `--input` has only main: any other branch is unknown and refused (exit 2).
- `read` names the head when the tools were built, also if the draft changes during the run.
- The draft changes during the run: the library's guard stops further tool calls (mcp.roletools.draft_changed); unchanged here.
- A draft whose head cannot be read as a song: the library offers no core song tools; the answer still names branch and version.
- `main_head` and `main_unchanged` stay as they are (proposals and the person's song are main's).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio role run` MUST accept `--branch NAME` and bind the role's tools to that branch (default main, unchanged).
- **FR-002**: Every answer of `studio role run` given after the role's tools are built (dry run, finished run, a run the tool loop
  stopped) MUST name `read`: the branch and the version id the tools read. A refusal before the tools are built (unknown branch,
  usage error) has no `read`.
- **FR-003**: With `--events`, a tool event whose result names the version read (draft runs) MUST carry it as `read_from`
  `{branch, revision}`; events of main runs are unchanged.
- **FR-004**: An unknown branch MUST be refused with `studio.usage.role_branch` (exit 2) before any provider call; nothing is staged.
- **FR-005**: For a role that proposes changes, a run on a branch other than main MUST say before sending, in `draft_note` of the
  answer (also of a dry run) and as a warning: "proposing is not possible on a draft: proposals are made against main's head, so
  this run on '<branch>' can stage none". The run is not refused.
- **FR-006**: Without `--branch` the tools, the requests sent and the answer's other fields MUST stay as before.
- **FR-007**: Tests on the user's way (the studio command line with an in-process mock provider) cover each acceptance with a
  planted fault: the binding dropped (AC-1), an answer without `read` (AC-2), a refusal after a provider call (AC-3), a dry run
  without the note (AC-4).

### Key Entities

- **read**: `{"branch": NAME, "revision": "rev_..."}`, what the role's tools read.
- **draft_note**: one sentence, present only for proposing roles on a draft.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted song, 2 of 2 song-reading tool events of a draft run name the draft's branch and version; the planted
  "binding dropped" copy is rejected.
- **SC-002**: 100% of the tested answers (main, draft, dry run) name branch and version.
- **SC-003**: An unknown branch makes 0 provider calls and stages 0 proposals.
- **SC-004**: 4 planted faults, 4 rejected.

## Assumptions

- The library binding (MG-1955) is correct and tested by mcp.role_tools_draft_snapshot; this feature only passes it on and prints it.
- Song kinds covered: every song with branches in a project (`--project`); a song read with `--input` has only main.
- Only mock and replay providers run roles on the command line (unchanged); no outbound connection, 0 USD; the tool loop runs
  once and nothing is resent or sent to another provider (unchanged).
- The MGL schema and grammar are not changed.
