# Feature Specification: Plain-English comments on public interfaces

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1168-mg-1168-plain-english-comments-on-public-interfaces-from`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1168 (engineering allocation draft alloc-eng.md, from the Round 8 plan R8F09; priority P2; batch S4).
Scope as drafted: every declaration in public headers (include/) and every tools/ command entry has a one-line comment
saying what it does in plain words; musical-intent comments per R8F09. Acceptance as drafted:
`governance.header_comments`: 0 uncommented public declarations; a planted uncommented one fails. Predecessors:
MG-1029 (product target split and moves of analysis, midi, export, ai), MG-1030 (moves of generators, orchestration,
cli, mcp). Context (F09 planning, `docs/lab/engineering/rounds/round8/planning/F09-capability-layout.md`): about 531
public headers today; many comments record history ("which MG added what") rather than musical intent; workspace schema
SQL files are sha256-pinned and must not be edited, not even their comments; F09's Q3 default limited comment cleanup
to files a feature already touches, and this feature is the explicit pass for public declarations only. tools/ command
entries: the commands of mg_ledger, mg_evidence, mg_repo_check and job_run.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Must the count reach 0 in one change, or can it shrink step by step? → A: Step by step inside the feature: the check
  first records the baseline count and fails only if the count grows; subsystems are commented in separate commits; the
  feature is recorded pass only when the count is 0, and from then on any uncommented declaration fails.
- Q: What counts as "a comment directly above" a declaration? → A: A line comment (`//`, `///`) or block comment ending on
  the line immediately above the declaration; template, attribute and export-macro lines between the comment and the
  declaration are allowed; a trailing comment on the same line also counts.
- Q: How does the check tell a history-only comment from a plain-English one? → A: After removing feature ids (MG-NNN,
  RP-NNN and similar), dates, file paths and URLs, the comment must still have at least three words; otherwise it is
  history-only and does not count.
- Q: Where do tool command descriptions come from? → A: From one description field in each tool's command table, used
  both by the help output and by the check, so source and help can never differ.

### Session 2026-12-23

- Q: Does an uncommented public data member or enum value fail when its type is commented? → A: No. The independent
  reader's repair (reader aa4d, requirements.md R06): the type's comment covers enum values and public data members;
  public member functions, nested types and aliases need their own comment (FR-001).

## User Scenarios & Testing *(mandatory)*

The users are a contributor with basic programming skills browsing the public headers or a tool's command list, who
needs to know what each item does without reading its implementation or its history.

### User Story 1 - Every public declaration says what it does (Priority: P1)

A contributor opens any public header and sees, directly above each public declaration, a one-line plain-English
comment saying what it does; for musical functions, the comment says the musical intent (for example "picks the next
chord so the bass moves by step where possible").

**Why this priority**: the public headers are the map of the product; R8F09 asks for intent comments.

**Independent Test**: run the check on the repository (0 uncommented) and on a planted header with one uncommented
declaration (fails, naming file, line and declaration).

**Acceptance Scenarios**:

1. **Given** the public headers after the pass, **When** `governance.header_comments` runs, **Then** it reports 0
   uncommented public declarations and passes.
2. **Given** a planted header with one uncommented public function, **Then** the check fails and names the file, line
   and declaration.
3. **Given** a comment that is only a feature id or a history note (for example "MG-123 added this"), **Then** it does
   not count as a plain-English comment and the check fails for that declaration.

---

### User Story 2 - Every tool command says what it does (Priority: P1)

A contributor lists a tool's commands and each command entry has a one-line plain-English description, both in the
source and in the tool's help output.

**Why this priority**: the tools are used daily by the lead and agents; their command lists are the entry point.

**Independent Test**: every registered command of each tool has a description line; a planted command without one
fails.

**Acceptance Scenarios**:

1. **Given** each tool's command table, **Then** every command has a non-empty one-line description.
2. **Given** a planted command entry without a description, **Then** the check fails and names the tool and command.

---

### User Story 3 - Pinned files stay unchanged (Priority: P1)

The pass changes no pinned file: workspace schema SQL files, the 23 registration paths, frozen records and anything
whose bytes a record pins.

**Why this priority**: their hashes are evidence.

**Independent Test**: the protected file set has 0 changed bytes after the pass.

**Acceptance Scenarios**:

1. **Given** the protected file set, **Then** the diff is empty; any public declaration inside a pinned file is listed
   as "pinned, not commented" and does not fail the check.

### Edge Cases

- Overloads and closely related declarations grouped under one comment: one comment covering a contiguous group counts
  for the group.
- Enum values, struct fields and constants inside a commented type: the type's comment counts for them unless they are
  separately public functions.
- Declarations generated by macros: the macro use needs the comment.
- Private and detail namespaces and implementation headers under src/ are not public and are not checked.
- A comment that only restates the name (for example "Gets the tempo." for `getTempo`) is allowed; the rule is one
  plain line, not a quality grade.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every public declaration (functions, classes, structs, enums, type aliases, constants and variables at
  namespace or public class scope) in include/ MUST have a one-line plain-English comment directly above it. Public
  class scope means members after `public:`, or members before any access label in a `struct` (a `class` starts
  private). Namespaces named `detail` or `internal`, or ending in `_detail`, are not public. A macro use that declares
  something needs the comment on the macro use line. Enum values and public data members of a commented class,
  struct or enum are covered by the type's comment; public member functions, nested types and aliases need their own
  comment.
- **FR-002**: A comment that consists only of feature ids, dates, spec paths or history notes MUST NOT count.
- **FR-003**: Musical functions' comments SHOULD state musical intent (reviewed by hand; the check does not grade it);
  history notes (feature ids, dates, "added by" wording) in any comment the pass touches MUST be removed, also when
  enough words remain for the comment to count (the ledger keeps history).
- **FR-004**: Every command entry of mg_ledger, mg_evidence, mg_repo_check and job_run MUST have a one-line description
  shown in its help output. Other tools (for example under tools/daw and tools/release) are out of scope.
- **FR-005**: `governance.header_comments` (run as `mg_repo_check header-comments`) MUST name file, line and item for
  every uncommented public declaration or command entry, and fail as FR-009 sets out. It exits 0 when passing, 1 on a
  failure and 2 on a bad option or unreadable input, and finishes in under 30 seconds.
- **FR-006**: Pinned files MUST NOT be edited; their declarations MUST be listed as "pinned" and MUST NOT fail the
  check. Pinned means named in the 23 registration paths (`mg_ledger registration-paths`), in any tracked
  `*frozen.json`, or a workspace schema SQL file (none of these is a header today; the rule guards future moves).
- **FR-007**: The check MUST have planted fixtures: an uncommented public function, a history-only comment, a command
  without a description, a grouped overload set (passes; a group is declarations on consecutive lines with no blank
  line between), a declaration in a detail namespace (passes) and an uncommented declaring macro use (fails).
- **FR-008**: The pass MUST change comments only in include/; in the four tools the only code change is the command
  table of FR-012 (with a `--list-commands` option), and every existing help line keeps its meaning. Every test result
  MUST be unchanged, shown by the targeted test runs before and after recorded in the feature's evidence.

- **FR-009**: The check MUST record the baseline count and fail only on growth until the count first reaches 0; the
  feature is recorded pass only at 0, after which any uncommented declaration fails. The baseline lives in
  `tools/repo_check/header-comments-baseline.txt` as one line `count N`; a commit may lower N, never raise it.
- **FR-010**: A comment counts when it is a line or block comment ending on the line immediately above the declaration
  (template, attribute and export-macro lines in between allowed) or a trailing comment on the same line.
- **FR-011**: A comment MUST still have at least three words after removing feature ids, dates, file paths and URLs,
  otherwise it is history-only. A feature id is a capital-letter prefix and a hyphen followed by digits (MG-123, RP-45);
  a date is digits in the form 2026-12-10; a path is a word containing `/` or ending in a file extension; a URL starts
  with `http`.
- **FR-012**: Each tool command's description MUST come from one field in the tool's command table used by both the help
  output and the check; the check reads it from each built tool's `--list-commands` output (`name<TAB>description`).

### Key Entities

- **Public declaration**: file, line, kind, name, comment text or none, pinned flag.
- **Command entry**: tool, command name, description.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 uncommented public declarations and 0 commands without a description (check output) when the feature is
  recorded pass (FR-009).
- **SC-002**: 0 comments that consist only of ids or history count as comments.
- **SC-003**: 0 changed bytes in pinned files.
- **SC-004**: Every planted fixture gives its expected result.

## Assumptions

- MG-1029/1030 have moved headers and code first, so comments are written once in their final place. Implement starts
  only after both are recorded pass; if they slip, the check and command tables may land first, with the comment pass
  waiting.
- "Public" means under include/ and outside detail or internal namespaces; src/ headers are internal.
- Tool commands are the registered sub-commands of each tool's command table.
- No product behaviour changes.
