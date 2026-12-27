# Feature Specification: One creation path for every new song (MG-2179)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2179-mg-2179-song-workspace-system-create-part-2`)
**Created**: 2026-12-22
**Status**: Draft (spec ahead; not implemented)
**Input**: Ledger MG-2179 (CAP-0542 part 2), AC-3: "The new song wizard, the AI flow and studio song create all go
through one creation path and give the same initial workspace." Test `backlog.cap_0542b.ac01_one_new_song_creation_path`
[fail: the AI flow adds a default track the others lack].

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing authorization, not owner approvals.

- Q: How does the command-line title rule meet the shared empty-title default, given `midigenesis_ws create` requires
  `--title`? → A: `--title` stays required (its usage message is unchanged); a title that is empty or only spaces after
  trimming gets "Untitled song" like the other routes.
- Q: What does `studio song create --input FILE` keep from the file's own title? → A: the file's title, trimmed, as
  today; only an empty title changes, from "studio" to "Untitled song" (a visible change, named in the command reference).
- Q: Where is the new-song mark kept? → A: as an added field on the song's creation event (route: wizard, ai_window or
  cli); the first version's reason stays "workspace created".
- Q: Does the comparison include drafts and checkpoints? → A: no; only the FR-005 summary, so the wizard's draft
  checkpoint and the studio's session start marker are not compared.
- Q: Which language is the default title in? → A: the stored default is the existing English "Untitled song" constant;
  the window may display a translation, but the stored title is the same in every route.

## Background

Today three person-facing routes make a new song, and they meet only at the low-level workspace creation step:

- the new-song wizard in the studio window creates a song folder, then stores the brief and provider drafts;
- the AI new-song window, on Apply, creates a song folder, then stores the AI's chart song as a second version;
- the command line creates an empty song folder (`midigenesis_ws create DIR --title T`), and `studio song create --input
  FILE` makes a song in memory from a file before planning.

Each route chooses its own default title and its own way to reach the creation step; nothing shared states what a new song
contains. Nothing today adds a default track, but nothing stops one route from doing so (the composer session's seed plan,
for example, has a default pad track). This feature gives the three routes one shared creation step and a check that the
initial workspace they produce is the same.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every new song starts the same (Priority: P1)

A person who makes a new song through the wizard, through the AI window or from the command line gets the same starting
song: the same title rule, one main branch, and a first version with no tracks, no notes, no plan and no locks. What each
route does next (drafts, the AI's chart, a plan) is a later version or a draft, never part of the first version.

**Why this priority**: it is the acceptance criterion; a route that quietly adds content makes songs differ by how they
were started.

**Independent Test**: create one song through each of the three routes with the same title, and compare their initial
workspaces; then plant an extra default track in one route's first version and see the comparison fail.

**Acceptance Scenarios**:

1. **Given** the title "Night Drive", **When** a song is created through the wizard, the AI window and the command line,
   **Then** the three initial workspaces are equal in title, branch list, and first version content (score, plan state,
   constraints, locks).
2. **Given** the AI route adds a default track to its first version (planted fault), **When** the comparison runs,
   **Then** it reports the AI route as different and names the extra track.
3. **Given** an empty title, **When** each route creates a song, **Then** every route uses the same default title
   ("Untitled song").
4. **Given** the AI window stores its chart song, **When** the song is inspected, **Then** the chart is the second version
   and the first version is the shared empty start.

### User Story 2 - The shared step is the only way a route creates a song (Priority: P2)

A maintainer who adds a fourth new-song route reuses the shared step; a route that creates a song another way is found
by the test.

**Independent Test**: each of the three routes records that it went through the shared step; a route that bypasses it
fails the test.

**Acceptance Scenarios**:

1. **Given** the three routes, **When** each creates a song, **Then** the song's creation record says it was made by the
   shared new-song step and names the route (wizard, AI window or command line).
2. **Given** a route that calls the low-level creation directly (planted), **When** the test runs, **Then** its creation record
   lacks the new-song mark, and the test fails and names that route.

### Edge Cases

- A folder that already holds a song: each route keeps its own existing refusal; nothing is created or overwritten.
- The AI window's scratch workspace in memory (used before Apply) is not a new song and is out of scope; only the song
  folder created on Apply counts.
- `studio song create --project DIR` works on an existing song and creates nothing; only `--input FILE` creates a song.
- Classic .mgproj files: File > New in the classic editor makes an unsaved score without a song folder; it is out of
  scope (no workspace is created).
- Other creators (tool server workspace creation, lab and judge helpers, test probes) are not person-facing new-song
  routes and keep their current behaviour; naming them for a later id is a ruling for the lead.
- Song folders created before this feature open unchanged; nothing is rewritten.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: There MUST be one shared new-song creation step that every in-scope route uses to create a song.
- **FR-002**: The shared step MUST produce: the workspace title (trimmed; "Untitled song" when empty), one main branch,
  and a first version with an empty score (no tracks, no notes), no plan, no constraints beyond the defaults and no locks,
  with the reason "workspace created".
- **FR-003**: The wizard, the AI new-song window (on Apply) and the command line's song creation (`midigenesis_ws
  create` and `studio song create --input`) MUST create their song only through the shared step.
- **FR-004**: Anything a route adds after creation (drafts, an imported chart, a plan) MUST be a later version, a draft
  or a checkpoint, never part of the first version.
- **FR-005**: An initial-workspace summary MUST be defined (title, branch names and kinds, first version's content
  references, plan state, author and reason, kinds of recorded events) and used to compare routes; ids, times, drafts, checkpoints and later versions are excluded, and the route named by the
  new-song mark is reported but not compared.
- **FR-006**: The comparison MUST name the route that differs and the field that differs (for example an extra track).
- **FR-007**: Existing refusals (occupied folder, a song already open, unwritable folder) MUST keep their messages and
  MUST leave nothing created; if a folder that already holds a song still reaches the shared step, it MUST refuse and
  never open that song as a new one.
- **FR-008**: Creation MUST stay offline: no route contacts a provider while creating the song; the AI route's provider
  call happens before Apply under its existing consent, and creation never resends it.
- **FR-010**: The shared step MUST mark the song's creation record as a new song and name the route (wizard, ai_window
  or cli); the mark is an
  added field, so readers that do not know it are unaffected, and songs created another way have no mark.
- **FR-009**: Existing song folders MUST open unchanged (old route); no stored song is rewritten.

### Key Entities

- **Shared new-song step**: the one place that turns a title into a new song.
- **Initial-workspace summary**: the comparable description of a song as created (FR-005).
- **Route**: wizard, AI window, command line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the same title, the three routes give equal initial-workspace summaries (3 of 3).
- **SC-002**: A planted extra default track in any one route's first version is detected and named (3 of 3 routes).
- **SC-003**: An empty title gives "Untitled song" in all 3 routes.
- **SC-004**: A planted route that bypasses the shared step is detected by its missing new-song mark (1 of 1).
- **SC-005**: The existing new-song tests (wizard, simple mode, pad/bass guard on new songs) still pass with no change to
  their expectations.
- **SC-006**: `studio song create --input` with a file that has no title gives "Untitled song" (was "studio"), and the
  command reference says so.

## Assumptions

- "Studio song create" in the AC is read as the command line's song creation: `midigenesis_ws create` (an empty song
  folder) and `studio song create --input FILE` (a song made in memory from a file, before import). `studio song create
  --project` creates nothing. This is the smallest testable reading, recorded as a reversible lead decision.
- "The same initial workspace" means the song as created (FR-005 summary), before any route-specific drafts, imports or
  plans; the studio's session start checkpoint is session data, not the initial workspace.
- The AI window's command-line title rule (first 6 words of the sentence) stays; only the empty-title default is shared.
- Song kinds covered: song folders and in-memory songs made by the routes above; classic .mgproj out of scope.
