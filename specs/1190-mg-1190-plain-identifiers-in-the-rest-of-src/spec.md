# Feature Specification: Plain identifiers in the rest of src/

**Feature Branch**: `specs/r8-1187-1196` (spec folder `specs/1190-mg-1190-plain-identifiers-in-the-rest-of-src`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1190 (allocated from the engineering allocation draft, section F3 "remove rounds"; batch R1). Owner, PM
session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept. Scope as drafted:
"src/ai, cli, mcp, studio, workspace, shell: same rule as MG-1189." Acceptance as drafted: "must match
`governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; CLI command names unchanged or
aliased". Predecessors: MG-1189 (include/ and the seven Qt-free core folders, whose rules this feature reuses) and
MG-1030 (the CLI and studio command layout).

There is no `src/studio` folder at this base: the studio commands live in `src/cli/studio`. "The rest of src/" is
therefore every `src/` folder outside MG-1189's seven: `src/ai`, `src/arrange`, `src/cli` (with `src/cli/studio`),
`src/cli_ws`, `src/composer`, `src/gui`, `src/mcp`, `src/mgl`, `src/orchestration`, `src/pianoroll`, `src/platform`,
`src/qt`, `src/shell`, `src/timeline`, `src/visualhost`, `src/workspace`, `src/workspace_qt`, plus `src/CMakeLists.txt`.
Measured on `c034e1d7c` (read-only, plain case-blind word search; the inventory gives exact rows): about 356 lines in
165 files carry a round word. Most are comments (history tags "MG-677 (R6-043)", "Chore C45 (Round 7 L5a)"). The
rest: command help and catalog text (for example "the R6-004 freeze" in `studio lab` help), generated page headings
(`studio_catalog.cpp`, `diagnostic_census.cpp`), schema ids written into files (`midigenesis.r6.brief_targets.v1` and
32 other `midigenesis.r6.*` ids, shared with the core), the listening label "exploratory listening; round8 build, not
main" and the default build branch `round8/integ` in `src/cli/studio_listen.cpp`, test names in messages, and the
rounding helper `round4` in `src/orchestration/independent_critic.cpp` (other meaning: four decimals). No CLI command
name, option name or MCP tool name carries a round word.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where do the before and after command-name lists come from? → A: The studio registration table as printed into
  the command catalog page (`docs/lab/reference/cli/command-catalog.md`, command and option columns), the top-level
  `midigenesis --help` command list, and the MCP tool names the MCP server lists; all three are captured before the
  first edit and after the last, sorted, into `commands-before.txt` and `commands-after.txt`.
- Q: Do the CMake files under `src/` belong to this feature or to MG-1192? → A: To this feature: `src/CMakeLists.txt`,
  `src/cli_ws/CMakeLists.txt`, `src/cli/studio/studio_sources.cmake` and any other CMake file under `src/`; MG-1192
  keeps `cmake/`, the root `CMakeLists.txt`, presets and workflows.
- Q: Does changing help text break anything recorded? → A: Help text is not persisted; only the generated catalog page
  repeats it, and that page is regenerated in the same change (FR-003). No recorded run reads help text.
- Q: How are Qt GUI tests run for the targeted check? → A: With `QT_QPA_PLATFORM=offscreen` and a timeout, as every
  GUI test of this repository; GUI binaries are never started on screen.

## User Scenarios & Testing *(mandatory)*

The users are engineers reading the CLI, MCP, workspace and studio code, people reading command help, and scripts and
saved files that depend on command names, options, schema ids and output bytes.

### User Story 1 - Plain comments, help text and names (Priority: P1)

History tags in comments lose their round word but keep the feature id; help and description text a person reads in
`--help` or the command catalog says what a thing is, not which round added it; any identifier with a round word gets
a plain name.

**Why this priority**: help text is user-facing, and comments are most of the matches.

**Independent Test**: the inventory reports 0 live rows in the area beyond the kept lines; test list identical; every
command name and option is unchanged.

**Acceptance Scenarios**:

1. **Given** the changed area, **When** the inventory runs, **Then** its live lines for the area equal the kept-lines
   rows not marked `other-meaning`.
2. **Given** the command list before and after (`studio --list-commands` style listing and the MCP tool list), **When**
   they are compared, **Then** every command name, option name and tool name is identical.
3. **Given** the trees before and after, **When** `ctest -N` lists the Release tests, **Then** counts and sorted names
   are identical.

---

### User Story 2 - Saved files, schema ids and outputs unchanged (Priority: P1)

Schema ids, keys written into files, generated pages compared with committed copies and labels written into records
keep their bytes; a rename of any of them needs a versioned migration that still reads the old form.

**Why this priority**: recorded runs, experiment outputs and old projects must keep loading and comparing equal.

**Independent Test**: golden, catalog, schema and old-project load tests pass with no expected file changed.

**Acceptance Scenarios**:

1. **Given** a file written with a `midigenesis.r6.*` schema id before the change, **When** it is read after, **Then**
   it is accepted as before.
2. **Given** the generated census and relation pages, **When** they are regenerated after the change, **Then** they
   equal the committed pages byte for byte.
3. **Given** the command catalog page, **When** it is regenerated after the help-text change, **Then** the committed
   page is that regenerated page and its check passes; its heading text (written by `studio_catalog.cpp`) is unchanged.

### Edge Cases

- Help text is also the source of the generated command catalog (`docs/lab/reference/cli/command-catalog.md`): a help
  text change regenerates that page in the same change (its check `governance.r6_studio_catalog_docs` stays green).
- A help string is copied word for word into a test's committed expected output (other than the catalog page): it is
  kept unchanged with reason `persisted`, so no expected file other than the catalog page changes (FR-007).
- `round4` (and MG-1189's `pyRound6`/`round6`) are other-meaning uses: listed, not renamed.
- The listening label and the default build branch name in `studio_listen.cpp` are written into listening records and
  name a real branch: kept as persisted (their reason in the kept list is `persisted`).
- A comment names a CTest test (MG-1165) or a path under `docs/lab/engineering/rounds/` (MG-1195): kept and listed.
- A schema id is shared by the core (MG-1189's area) and this area: kept in both; a future rename is a separate
  versioned change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The area MUST be every tracked file under the `src/` folders listed in Input (all of `src/` except
  MG-1189's seven core folders), including the CMake files under `src/` (`src/CMakeLists.txt`, `src/cli_ws/CMakeLists.txt`,
  `src/cli/studio/studio_sources.cmake`).
- **FR-002**: The rules of MG-1189 (its spec FR-002..FR-005, FR-010 and FR-012 and its `contracts/comment-rules.md`)
  MUST apply unchanged: identifiers with a round word renamed with every user and no
  alias; history comments reworded keeping the MG id; round-prefixed plan ids dropped beside an MG id, else kept as
  `plan-id`; persisted strings kept or migrated with a versioned migration and a load test; test-name and dated-path
  lines kept for MG-1165 and MG-1195; other-meaning uses added to the other-meaning list.
- **FR-003**: Command help and description text MUST lose round words where they are history (for example "the R6-004
  freeze" becomes "the frozen brief set"); the generated command catalog page MUST be regenerated in the same change
  and its check MUST pass.
- **FR-004**: Every CLI command name, option name and MCP tool name MUST be unchanged; if one with a round word is
  found at implementation, it MUST get a plain name and keep the old one as an alias that prints the same output.
- **FR-005**: Schema ids (`midigenesis.r6.*` and any other id with a round word), keys written into files, labels
  written into records and default branch names MUST keep their bytes in this feature.
- **FR-006**: The set of registered CTest names MUST be unchanged: `ctest --preset windows-msvc-release -N`, test-name
  lines sorted, count and list identical.
- **FR-007**: Outputs MUST be unchanged apart from the regenerated catalog page of FR-003: golden, frozen-output,
  schema, catalog and old-project load tests pass; Windows outputs stay byte-identical.
- **FR-008**: Evidence MUST be kept in this spec folder's `evidence/`: `ctest-before.txt`, `ctest-after.txt`,
  `commands-before.txt`, `commands-after.txt` (command, option and tool names, sorted), `summary-before.txt`,
  `summary-after.txt` and `kept-lines.tsv` (`path line reason owner`); before files are taken before the first edit.
- **FR-009**: After the change the area's live lines MUST equal the kept-lines rows not marked `other-meaning`, and the
  touched ratchet rows MUST be lowered with `--lower-ratchet`.

- **FR-010**: GUI tests in the targeted run MUST use `QT_QPA_PLATFORM=offscreen` with a timeout; the command lists
  of FR-008 MUST come from the catalog page, `midigenesis --help` and the MCP tool list, sorted.

### Key Entities

- **Kept line**: path, line, reason (`persisted`, `test-name`, `dated-path`, `other-meaning`, `plan-id`), owner.
- **Command name row**: program, command, options, MCP tool name.

## Success Criteria *(mandatory)*

- **SC-001**: 0 live round-word history comments, help phrases and identifiers in the area outside the kept lines:
  the inventory `--summary` live lines for the area equal the rows of `evidence/kept-lines.tsv` not marked
  `other-meaning`.
- **SC-002**: 0 differences between the command, option and tool name lists before and after.
- **SC-003**: Test count and names identical before and after.
- **SC-004**: 100% of golden, schema and old-project load tests pass with no expected file changed except the
  regenerated catalog page.

## Assumptions

- MG-1189 has landed and its rules, other-meaning list and kept-line format are reused.
- MG-1030's command layout is in place; no command moves in this feature.
- Schema-id renames, if ever wanted, are a separate versioned feature.
