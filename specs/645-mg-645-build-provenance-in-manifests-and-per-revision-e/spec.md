# Feature Specification: Build provenance in manifests and per-revision engine version (MG-645)

**Feature Branch**: `feat/mg-645-build-provenance`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-645 (R6-003) Build provenance in manifests and per-revision engine version. Why: theme
T6 (Reproducibility); informs paper reasons C19-R1, C20-R1 (inventory.md; moves no claim reason). Who: people and agents
using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: a result can name the
build that made each revision (C19-R1, C20-R1). Acceptance scenarios: Each new revision stores compiler, /fp, build type
and engine version; old revisions read as `unknown` without migration errors; `midigenesis --version --json`,
`midigenesis_ws --version --json` and `midigenesis_ws_mcp --version --json` print the same four fields plus the source
commit and the Qt flag; a tree configured with uncommitted changes reports the `-dirty` commit. Failure that must be
detectable: Any revision written after the change lacks a field, or a pre-change project fails to open."

## Clarifications

### Session 2026-12-04

- Q: How does the workspace schema change for the new per-version values? → A: Additive columns with default `unknown`;
  the schema version bump is recorded; projects saved before the change open read-write.
- Q: Where does the compiler string come from? → A: From a header generated when the tree is configured, holding the
  compiler identity and version and the `/fp` flag; it is Qt-free.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections,
  0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every saved version names the build that made it (Priority: P1)

A person or agent saves versions of a song in a workspace (through the studio, `midigenesis_ws` or the workspace MCP
tools). Later an experiment runner or a reader of a result asks which build produced each version: which compiler and
its full version, which floating-point mode (`/fp`), which build type and which engine version. Each version answers
these four questions on its own, so versions written by two different builds in the same workspace stay
distinguishable.

**Why this priority**: Without per-version provenance a result cannot name the build that produced it (paper reasons
C19-R1 and C20-R1); determinism and reproduction studies in Round 6 depend on it.

**Independent Test**: `core.r6_revision_provenance` creates a workspace, commits versions, reads them back and checks the
four fields on every version, including versions written by a second (fixture) build.

**Acceptance Scenarios**:

1. **Given** a workspace created by this build, **When** the root version and any later committed version are read back,
   **Then** each version carries a non-empty compiler (compiler identity and full version), `/fp` mode, build type and
   engine version, equal to this build's values.
2. **Given** a workspace that contains versions written by two different builds (the second simulated by a fixture whose
   provenance values differ), **When** the history is read, **Then** each version reports its own build's four values
   and the two sets differ exactly where the builds differ.
3. **Given** a version whose provenance values are empty or longer than the allowed bound (64 bytes), **When** it is
   written, **Then** the store refuses it with the existing constraint diagnostic `ws.store.constraint` and nothing is
   committed.
4. **Given** a workspace history exported to the portable history description, **When** it is exported and imported
   again, **Then** every version keeps its four values; versions with unknown values leave them out, so descriptions
   made before this feature keep their digest.

---

### User Story 2 - Projects saved before the change open unchanged (Priority: P1)

A person opens a workspace saved by an earlier build (before provenance existed). It opens read-write without a
migration error, its existing versions report each missing provenance value as `unknown`, its head is unchanged, and
the next version saved records this build's provenance.

**Why this priority**: Opening every existing project is a hard requirement; a pre-change project that fails to open
means the feature is not done.

**Independent Test**: `core.r6_revision_provenance` reads a version stored without provenance and gets `unknown` for each
missing field; the SQLite workspace suite opens a workspace turned back into the previous schema version and upgrades it
in place.

**Acceptance Scenarios**:

1. **Given** a workspace saved with the previous schema version, **When** it is opened by this build, **Then** it upgrades
   in place (with the usual safety copy), opens read-write, the head version token is unchanged and the integrity check
   reports no problem.
2. **Given** that upgraded workspace, **When** its old versions are read, **Then** compiler, `/fp` mode and build type read
   as `unknown` and an engine version that was never recorded reads as `unknown`.
3. **Given** that upgraded workspace, **When** a new version is committed, **Then** the new version records this build's
   four values while the old versions stay `unknown`.

---

### User Story 3 - Command-line programs print their build provenance as JSON (Priority: P1)

An experiment runner checks, before a registered run, that each program it will call is the build it expects. It runs
`midigenesis --version --json`, `midigenesis_ws --version --json` and `midigenesis_ws_mcp --version --json` and gets one
JSON object from each with the same fields: compiler, `/fp` mode, build type, engine version, source commit and the Qt
flag. Plain `--version` keeps its current one-line output.

**Why this priority**: The Round 6 experiment runner refuses runs on the wrong build by comparing exactly these fields.

**Independent Test**: `cli.r6_version_json` runs each program (the Qt-free `midigenesis` in every build tree, the two
workspace programs where they are built) and checks the JSON fields and that all programs of one tree agree.

**Acceptance Scenarios**:

1. **Given** a built tree, **When** `midigenesis --version --json` runs, **Then** it exits 0 and prints one JSON object with
   the keys `compiler`, `fpMode`, `buildType`, `engineVersion`, `sourceCommit` and `qt`, all non-empty.
2. **Given** a tree built with the Qt programs, **When** `midigenesis_ws --version --json` and
   `midigenesis_ws_mcp --version --json` run, **Then** each exits 0 and prints the same six values as `midigenesis` of that
   tree.
3. **Given** any of the three programs, **When** `--version` runs without `--json`, **Then** its existing one-line output
   is unchanged.
4. **Given** an unknown extra argument after `--version` (for example `--version --yaml`), **When** the program runs,
   **Then** it exits with the program's existing usage error exit code (2) and prints no JSON on standard output.

---

### User Story 4 - A modified source tree is visible in the source commit (Priority: P2)

A developer configures a build from a source tree with uncommitted changes. The source commit printed by
`--version --json` ends in `-dirty`, so a result produced by that build cannot pass as a clean commit. A tree configured
outside a git checkout reports `unknown`.

**Why this priority**: A clean-commit claim must never be made for a modified tree; evidence builds configure fresh from
a clean detached checkout, so their commit is exact.

**Independent Test**: `cli.r6_version_json` runs the configure-time commit capture against a temporary git repository
in a clean state, in a modified state and against a directory outside git.

**Acceptance Scenarios**:

1. **Given** a clean git checkout at commit C, **When** the source commit is captured, **Then** it is the 40-character
   commit C.
2. **Given** the same checkout with an uncommitted change, **When** the source commit is captured, **Then** it is C followed
   by `-dirty`.
3. **Given** a directory that is not a git checkout (or git is unavailable), **When** the source commit is captured,
   **Then** it is `unknown`.

---

### User Story 5 - Reproduce and export manifests carry the build (Priority: P2)

A person exports a song bundle; its reproducibility manifest (`generation_settings.json`, read by
`midigenesis reproduce`) names the build that wrote it with the same six provenance values, so a later reproduction can
tell whether it runs on the same build.

**Independent Test**: `cli.r6_version_json` exports a bundle with `midigenesis` and checks that the manifest's build
values equal that program's `--version --json`.

**Acceptance Scenarios**:

1. **Given** a song exported to a bundle, **When** its reproducibility manifest is read, **Then** it carries a `build`
   object with the six values equal to `midigenesis --version --json` of the exporting build.
2. **Given** a manifest written before this feature (no `build` object), **When** `midigenesis reproduce` reads it, **Then**
   it behaves as before.

### Edge Cases

- Versions written before the engine version existed (schema before 9) and before this feature: all four values read as
  `unknown`.
- A non-MSVC compiler (not a supported product build) reports its own compiler identity and `/fp` mode `unknown`.
- A build tree configured without a build type in a single-configuration generator reports build type `unknown`.
- A tree reconfigured after new commits records the commit at the latest configure (builds never re-run configure by
  themselves); evidence builds configure fresh, so their commit is exact.
- Workspace schema newer than this build: still refused as before (`ws.schema.newer`); this feature adds no new code.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every version the workspace service commits (root, edits, restores, merges, promotions) MUST record four
  provenance values: compiler (identity and full version), `/fp` mode, build type and engine version, each 1..64 bytes.
- **FR-002**: The workspace store MUST refuse a version whose recorded provenance value is empty or longer than 64 bytes
  with the existing diagnostic `ws.store.constraint`.
- **FR-003**: The workspace schema MUST gain the three new values per version through one additive migration (no table,
  index or row dropped or rewritten) whose new values default to `unknown`, with the schema version bump recorded;
  versions saved before it read compiler, `/fp` mode and build type as `unknown`, and a missing engine version reads as
  `unknown`.
- **FR-004**: A workspace saved with the previous schema MUST open read-write with an in-place upgrade, an unchanged head
  token and no integrity problem.
- **FR-005**: The command contract's version JSON MUST carry the four values (string `unknown` when not recorded); the
  portable history description MUST carry known values per version and leave unknown values out.
- **FR-006**: `midigenesis --version --json`, `midigenesis_ws --version --json` and `midigenesis_ws_mcp --version --json`
  MUST print one JSON object with `compiler`, `fpMode`, `buildType`, `engineVersion`, `sourceCommit` and `qt` and exit 0;
  all three come from one shared Qt-free source so programs of one tree print identical values.
- **FR-007**: The source commit MUST be captured when the tree is configured: the 40-character commit, suffixed `-dirty`
  when the tree has uncommitted changes (modified, staged, deleted or untracked files that git does not ignore), and
  `unknown` outside git or when git is unavailable.
- **FR-008**: The `qt` value MUST state whether the tree was configured with the Qt programs (`true`/`false`).
- **FR-009**: The reproducibility manifest of an exported bundle MUST carry a `build` object with the six values; manifests
  without it MUST still be read as before.
- **FR-010**: Plain `--version` output of the three programs MUST stay unchanged; `--version` followed by any argument
  other than `--json` MUST be refused with the program's existing usage error exit code (2) and print no JSON. No new
  exit code or diagnostic is introduced.
- **FR-011**: The composition core stays Qt-free and network-free (the configure-time compiler information is Qt-free); the feature makes no outbound connection, calls no
  provider and spends 0 USD; provenance values contain no personal paths, user names or credentials.
- **FR-013**: This is a build feature: it produces no experiment verdict (no `result.outcome`), runs no registered
  experiment and moves no claim reason; evidence goes under `.autonomy/evidence/MG-645/` (two-build fixture output,
  `cli.r6_version_json` output, build and test logs with command, exit code, log sha256 and revision).
- **FR-012**: The named tests `core.r6_revision_provenance` and `cli.r6_version_json` MUST exist and pass in the Release
  suite.

### Key Entities

- **Build provenance**: compiler (identity and full version, e.g. `MSVC 19.50.35717.0`), `/fp` mode (`precise`, `fast`,
  `strict` or `unknown`), build type (`Debug`, `Release`, `RelWithDebInfo`, `MinSizeRel` or `unknown`), engine version
  (`midigenesis <version>`), source commit (40 hex characters, optional `-dirty`, or `unknown`) and Qt flag.
- **Version provenance**: the first four values, stored with each workspace version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of versions written after the change carry all four provenance values (0 missing fields in
  `core.r6_revision_provenance`).
- **SC-002**: 100% of workspaces saved with the previous schema open without error and report `unknown` for every value
  they did not record.
- **SC-003**: The three programs of one build tree print identical values for all six fields (3 of 3 agree).
- **SC-004**: The source commit capture gives the exact commit for a clean tree, the `-dirty` commit for a modified tree
  and `unknown` outside git (3 of 3 cases).
- **SC-005**: Both named tests pass in the Release suite; existing workspace, schema and CLI suites stay green.

## Assumptions

- The engine version already recorded per version (schema 9) is reused as the fourth value; this feature adds the other
  three.
- `/fp` mode is the mode the composition core was compiled with; product builds use the compiler default (`precise`)
  unless a tree is configured otherwise (the Round 6 `/fp:fast` probe tree).
- Out of scope (preamble P2): Debug builds and tests, provider calls, `docs/lab/paper/`, the ledger and evidence index,
  pushes, tags and releases; `midigenesis_studio_core` gets the same flag in R6-061 with the same shared source.
