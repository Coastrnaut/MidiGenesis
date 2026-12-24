# Feature Specification: The form review of a song can be asked for from the studio command line and over MCP (MG-4172)

**Feature Branch**: `feat/mg-4172-form-review` (spec directory `4172-mg-4172-form-review-reachable`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Random re-check of MG-214, 2026-12-22: "the form review cannot be reached from the product". Ledger acceptance:
AC-1 first decide by reading which id already owns such a surface, and name it; AC-2 where none does, a studio command
and the MCP tool give the review of a song with bars and sections; AC-3 the report is the library's result unchanged.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults, not owner approvals.

- Q: How does each route wrap the review so that "unchanged" can be checked? → A: The command's JSON result is
  `{"schema": "mg.form_review/1", "branch", "revision", "review", "text"}`, where `text` is the text form of the next
  answer, and the MCP tool's result is `{"revision",
  "candidate", "review"}`; in both, `review` is exactly the library's JSON form of the review, and the equality check
  compares that member.
- Q: What does the command's text form show? → A: One line per section (`<label>  bar <first>, <bars> bars: <role>`,
  with `of <reference>` for a return or development), then `scheme: <scheme>`, `climax: <section or none>`, then one
  line per finding (`<severity> <code> bar <bar> <section>: <explanation>`). It is a reading aid only; the JSON is the
  record.
- Q: Is the MCP result paged like `score.sections`? → A: No. A review is one object per song version (one row per
  section); it is returned whole, and the server's usual response size limit applies unchanged.
- Q: Which version does the command review? → A: The head of `--branch` (default `main`, the studio command family's
  rule) of the song workspace the studio command is given, read only; a candidate is reviewed over MCP.
- Q: Must the two routes give byte-identical reviews for the same version? → A: Each route gives the library's review
  of its own input unchanged. The inputs are the same for a song with plain names and no `form` intent constraint, and
  then the `review` member is the same JSON text on both routes. Otherwise they may differ by design: MCP answers use
  the song's plain names (MG-3551) and MCP projects carry no intent constraints, while the command reviews the song
  version with its own constraints (plan step, research R2).

### Session 2026-12-23

- Q: What may a review of a song with no sections leave behind (independent reader aa4d)? → A: It reports
  `orch.form.no_sections` as the review does and changes no existing file of the song folder (SC-003; the two SQLite
  helper files SC-003 allows may appear).

## Ownership decision (AC-1)

Read on 2026-12-22 (the ledger, `src/cli/studio`, `src/mcp/tools`, `specs/`):

- MG-214 built the form review (per section: bars, energy, pitched note density, similarity to earlier sections, form
  role, letter scheme, climax, form-aware findings) as a library step used only inside the form specialist role. Its
  re-check found no product route to the review itself.
- MG-920 owns `studio analyze form-score`: a notes-only segmentation of a realised MIDI file (novelty and recurrence
  labels, the brief-level form score). It is a different analysis with a different input (a MIDI file, not the song's
  sections), so it does not own this surface.
- MG-3868 owns the form-aware flag of regeneration (it changes what is generated, not what is reported).
- MG-2376 is open backlog work that extends MG-214's detection (theme return after a coda change and more).
- The MCP inspection tools (`score.summary`, `score.sections`, `score.harmony`, ...) list sections, but none gives the
  form review.

Decision: no existing id owns a surface for the MG-214 form review, so MG-4172 adds one studio command and one MCP
tool (AC-2). MG-920's command stays unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for the form review of a song from the command line (Priority: P1)

A person (or an agent with a shell) has a song workspace and wants to know how the song is built: which sections are
the theme, which return or develop earlier material, which bring new material, where the climax is, and what the
form-aware checks found. They run one studio command on the song and get the review, with each section's first bar and
length.

**Why this priority**: The re-check names this gap; the command line is the route every other studio analysis uses.

**Independent Test**: Create a song whose sections are A, B (new material) and A again (an exact copy), run the command
and compare its output with the library's review of the same song version.

**Acceptance Scenarios**:

1. **Given** a song with sections A, B (new material) and a copy of A, **When** the person runs
   `midigenesis_ws studio analyze form-review` on it, **Then** the output lists the three sections in score order with
   first bar and bars, the roles theme, contrast and return, the scheme `A B A`, and the findings.
2. **Given** the same song, **When** the output is compared with the library's review of the same song version,
   **Then** they are equal field by field (AC-3).
3. **Given** a song with no sections, **When** the command runs, **Then** it reports `orch.form.no_sections` as the
   review does and changes no existing file of the song folder (SC-003).

---

### User Story 2 - Ask for the form review over MCP (Priority: P1)

An AI client connected over MCP opens a project and asks for its form review, of the head version or of a candidate,
with the same content as the command line gives.

**Why this priority**: AC-2 names the MCP tool; agents read songs over MCP.

**Independent Test**: Through the MCP server, open the same song and call the form review tool; its result equals the
library's review of the same version and the command's output for it.

**Acceptance Scenarios**:

1. **Given** an opened project, **When** the client calls `score.form`, **Then** the result holds the sections with
   first bar and bars, roles, scheme, climax and findings, equal to the library's review of that version.
2. **Given** a candidate of the project, **When** the client names it, **Then** the review is of the candidate, as the
   other score tools treat candidates.
3. **Given** an unknown project or candidate id, **When** the tool is called, **Then** it fails with the same codes the
   other score tools use and returns no review.

### Edge Cases

- A song with sections but no pitched notes: every section is `empty` and the review says so; nothing is invented.
- A section whose similarity cannot be measured (no pitched track with notes in both sections): its role is `unknown`
  and the scheme letter `?`, as the library gives it.
- The review never calls a model: it uses no provider, sends nothing and costs nothing (the library's offline review).
- The review reads only; the song, its history and its candidates are unchanged.
- A song locked by another writer can still be reviewed (reading only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command line MUST offer `studio analyze form-review` for a song workspace (the head of
  `--branch`, default `main`), giving `{"schema": "mg.form_review/1", "branch", "revision", "review", "text"}` in the
  studio family's JSON output, where `text` is the text form of the Clarifications, and that text without `--json`.
- **FR-002**: The MCP server MUST offer a read-only tool `score.form` for an opened project or one of its candidates,
  giving `{"revision", "candidate", "review"}`, not paged.
- **FR-003**: Both MUST give the library's review unchanged (AC-3): the same fields and values as the library's JSON
  form of the review for that song version. A copy built field by field is not allowed; the `review` member is that
  JSON. For a song with plain names and no `form` intent constraint the two routes give the same text.
- **FR-004**: Each section in the output MUST carry its label, first bar (1-based) and number of bars.
- **FR-005**: The review MUST run offline: no provider is consulted, nothing is sent and no cost is recorded.
- **FR-006**: Both routes MUST read only: the song, its versions, candidates and settings are unchanged.
- **FR-007**: A song with no sections MUST give `orch.form.no_sections` on both routes (exit code 5 on the command
  line, the validation class). On the command line, an unknown branch gives `ws.service.branch` (exit code 2), a
  folder that does not exist `ws.cli.not_found` and a folder without a song workspace `ws.cli.not_workspace` (both exit
  code 3); every other failure to open the song keeps the code and exit code that the studio family gives it. Over MCP, an unknown session, project or candidate, a project that is not open, or a candidate of another
  project gives `mcp.workspace.unknown_session`, `mcp.workspace.unknown_project`, `mcp.workspace.unknown_candidate`,
  `mcp.inspect.not_open` or `mcp.inspect.candidate_mismatch`, as the other score tools do. No partial review is
  returned with any failure.
- **FR-008**: MG-920's `studio analyze form-score` MUST stay unchanged.
- **FR-009**: The command and the tool MUST appear in the studio command catalogue and the MCP tool list with their
  input and output descriptions, like the other read-only commands and tools. The tool is not added to any role's
  curated tool subset (the subsets are unchanged).
- **FR-010**: Names: the MCP answer uses the song's plain names, as every MCP score answer does (MG-3551); the command
  reports the song's own names, as the other studio analyze commands do (nothing leaves the machine).

### Key Entities

- **Form review**: the MG-214 result for one song version: sections (label, first bar, bars, energy, density,
  similarities to earlier sections, role, reference, letter, exact return), scheme, climax, constraints, findings
  (code, severity, bar, section, tracks, explanation), known form metrics and a summary.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the same song version (plain names, no `form` intent constraint), the command's review, the MCP
  tool's review and the library's review are equal field by field (0 differences).
- **SC-002**: For the A, B, A song, 3 sections are listed with first bars and bar counts that match the song's sections,
  the roles theme, contrast, return and the scheme `A B A`.
- **SC-003**: A review run sends 0 requests, adds no version, and changes, renames or removes no existing file of the song
  folder; the database's two helper files (workspace.sqlite-shm, and workspace.sqlite-wal with 0 bytes) may appear. This
  is narrower than the first wording ("changes 0 bytes of the song folder"): a measurement on 2026-12-23 (`studio info
  --project` from program 751711186f, which opens a song the same read-only way) found every existing file unchanged but
  SQLite's workspace.sqlite-shm (32,768 bytes) and an empty workspace.sqlite-wal left behind; that reading a song leaves
  nothing behind in its folder is MG-4427.
- **SC-004**: A planted copy that drops one field of the review (for example the climax) is caught by the equality check
  on each route.

## Assumptions

- "A studio command" in AC-2 means a command of the studio command line family (`midigenesis_ws studio ...`, also `midigenesis_studio_core`), as every
  other studio analysis is offered; a studio window menu entry is not asked for. Reversible lead decision.
- The review is the library's offline review with no request constraints; the command includes the song's own intent
  constraints (a `form` letter scheme), as the form specialist role does. The MCP name `score.form` sits beside the other `score.*` inspection tools.
- The review's commentary comes only from a provider; offline it is empty, and the output keeps the field as the
  library gives it.
- No new MG id is needed for the tool list or catalogue entries; they are part of this feature.
