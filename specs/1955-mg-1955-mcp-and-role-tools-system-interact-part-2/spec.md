# Feature Specification: Role tools read the draft they are bound to, and say which revision they read

**Feature Branch**: `feat/r7-g134-roles` (group R7-G134, slot 3)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1955 (CAP-0405 part 2; actor system, artifact MCP and role tools; split part "role tool draft snapshot:
bind role tools to the draft revision"). AC-2: "Role tool inspection names the draft revision it read, and both routes
use the same helpers. Test mcp.role_tools_draft_snapshot [fail: A role tool reads the main branch instead of the draft.]"

## Measured today (before this feature)

- A role's workspace tools are always bound to the song's main branch. The core song tools (summaries, motifs,
  checks, drafts) read a copy of main's head, and the workspace song tools (song read and history) are offered without
  a branch choice, so they read main too.
- The guard that stops a run when the song changes underneath it watches main only.
- Nothing in a tool result or in the run record says which branch or revision a tool read.
- So a role asked to work on a draft (an alternative or a candidate's branch) reads main instead: its answers describe
  the wrong version.

## Clarifications

### Session 2026-12-22

Autonomous run (owner's standing rule: routine reversible choices take the recommended default; recorded here).

- Q: Where does a song-reading result name the branch and revision it read? → A: A JSON-object result gets one member
  `read_from` with `branch` and `revision`; any other result is wrapped as an object with `read_from` and `result` (the
  original text).
- Q: Do failed results and tools without song state get the read note? → A: No; only successful song-reading results.
- Q: Does a propose tool under a draft binding get the note and the draft identity? → A: Implementation finding (lead
  correction during implement): the workspace propose tool always reads main's head and refuses any other token, so
  under a draft binding it would base the candidate on main. It is therefore not offered under a draft binding, like the
  other main-only tools; proposing from a draft is left to a later id.
- Q: Is the revision id shown in statistics-only scope? → A: Yes; it is an opaque id, not the content-hash token that
  MG-1227 withholds, so the read note keeps it there too.
- Q: Does a draft binding change which tools a role has beyond the main-only tools? → A: No; every other tool of the
  role's set stays offered, with the same schema.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A role bound to a draft reads that draft (Priority: P1)

A person (or the studio's autonomous mode) asks a role to work on a draft branch of the song. Every song-reading tool
the role calls reads the head of that draft, never main, so the role's critique or proposal is about the version the
person is looking at.

**Why this priority**: This is AC-2's named failure ("A role tool reads the main branch instead of the draft").

**Independent Test**: A song workspace with main and a draft whose heads differ (different track count and note
counts). Role tools bound to the draft are called with scripted inputs (no provider); every song-reading result
describes the draft.

**Acceptance Scenarios**:

1. **Given** a song whose draft differs from main, **When** the role's tools are bound to the draft and a core song tool
   (for example the song summary) is called, **Then** its answer describes the draft's content, not main's.
2. **Given** the same binding, **When** the workspace song-read and song-history tools are called, **Then** they report the
   draft branch and its head revision; the model cannot choose another branch (the branch is not an offered parameter).
3. **Given** no binding (the default), **When** any existing route builds role tools, **Then** the tools, their offered
   schemas, their results and the run record's existing fields are exactly as before.

---

### User Story 2 - Inspection names the revision read (Priority: P1)

A person reviewing a role's work (or a record of it) can see which branch and which revision every song-reading tool
call read, so a stale or wrong read is visible.

**Why this priority**: AC-2's first clause ("Role tool inspection names the draft revision it read").

**Independent Test**: Under a draft binding, every song-reading result carries the branch and revision it read, and
the run record holds the bound branch and the revision read; both equal the draft's head.

**Acceptance Scenarios**:

1. **Given** a draft binding, **When** any song-reading tool returns a result, **Then** the result names the branch and
   the revision id it read, and they equal the draft's head at bind time.
2. **Given** any binding (main or draft), **When** the tools are built, **Then** the run record holds the bound branch and
   the revision read.
3. **Given** a draft binding, **When** the tool identity used by the tool census is read, **Then** every song-reading
   tool declares that it reads a draft branch ("draft_branch"), and tools without song state stay "stateless".

---

### User Story 3 - Both routes use one rule (Priority: P2)

The core song tools and the workspace song tools take their bound version from one shared rule, so the two can never
read different versions in one run.

**Independent Test**: A planted run in which one route is reverted to main is caught (the check names the route).

**Acceptance Scenarios**:

1. **Given** a draft binding, **When** a core song tool and the workspace song-read tool are called in one run, **Then**
   both name the same branch and the same revision.
2. **Given** the draft head moves during the run (someone commits to the draft), **When** the next tool is called,
   **Then** it is refused with a "bound branch changed" result and no further tool runs, as main's guard does today.

### Edge Cases

- The named branch does not exist: tool building is refused with `mcp.roletools.branch` before any tool exists.
- The named branch is "main": the same as no binding (byte for byte).
- The bound head cannot be read as a song (for example an empty or unparsable score): the core song tools are not offered,
  as for main today; the workspace song tools stay and still read the bound branch.
- Tools that are bound to the song but can only read main (the chart tools and the critique-support measure) are not
  offered under a draft binding, so no tool can read main by accident; the role's other tools stay.
- The workspace propose tool reads main's head only, so it is not offered under a draft binding (no candidate can be
  based on main by accident); main is never changed by any binding.
- The statistics-only content scope (MG-1227) still applies under a draft binding.
- The session binding of the composer (MG-611) already reads the session's own snapshot; it is not changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Building a role's workspace tools MUST accept an optional bound branch (default main).
- **FR-002**: Under a bound branch, every song-reading tool MUST read that branch's head as it was at bind time: the
  core song tools through a copy of that head, and the workspace song-read and song-history tools with the branch set by
  the binding (never offered to the model).
- **FR-003**: One shared rule MUST produce the bound version (branch, revision id, revision token and the song copy) for
  both routes.
- **FR-004**: Under a draft binding (any branch but main), every successful song-reading result MUST name the branch and
  the revision id it read (a `read_from` member, or a wrapper object for a non-object result); failed results are
  unchanged; the run record MUST hold the bound branch and the revision read for every binding.
- **FR-005**: Under a draft binding, the tool identity of every song-reading tool MUST declare "draft_branch"; tools
  without song state stay "stateless".
- **FR-006**: The guard MUST watch the bound branch's head: when it changes after bind time, the current call reports
  "bound branch changed" (`mcp.roletools.draft_changed`; `mcp.roletools.main_changed` stays the code for main) and every
  later call is refused without running.
- **FR-007**: Under a draft binding, tools that can read only main MUST NOT be offered: the song-bound tools (chart tools,
  critique-support measure) and the workspace propose tool.
- **FR-008**: A bound branch that does not exist MUST be refused (`mcp.roletools.branch`) before any tool is built.
- **FR-009**: With no binding or the binding "main", the offered tools, schemas, results, identities and existing run
  record fields MUST be unchanged.
- **FR-010**: Role tools stay read, analyse or propose only, at most 20 per role, addressed by opaque ids; no shell,
  file-system, network or code tool is added.
- **FR-011**: The test `mcp.role_tools_draft_snapshot` MUST cover FR-001..FR-009 on a planted workspace with no provider
  call, and MUST include planted runs in which (a) the core route and (b) the workspace route read main; each MUST be
  reported as caught.

### Key Entities

- **Role tool binding**: the branch the role's tools read (default main).
- **Bound version**: branch, revision id, revision token and a copy of the song at that head.
- **Read note**: the branch and revision id a song-reading result names.
- **Run record additions**: bound branch and revision read.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Under a draft binding, 100% of song-reading results in the test describe the draft and name its branch
  and revision; 0 describe main.
- **SC-002**: With no binding, 0 differences in offered tools, schemas and results against the main binding before this
  feature (the existing role tool and tool-safety tests pass unchanged; 0 golden files changed).
- **SC-003**: Both planted reverts (core route, workspace route) are caught: 2 of 2.
- **SC-004**: A missing branch builds 0 tools.

## Assumptions

- "Both routes" are the two ways a role's workspace tools read the song: the core song tools and the workspace
  (registry) song tools.
- No caller sets a draft binding in this feature; it is an option for the studio's draft work (autonomous mode, role
  runs on an alternative) to use later. No CLI flag, MCP tool or schema literal is added.
- The revision id is an opaque id; the revision token is used only to prepare a proposal and is never shown in
  statistics-only scope (MG-1227 rule unchanged).
