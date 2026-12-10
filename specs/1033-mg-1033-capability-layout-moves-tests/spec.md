# Feature Specification: Capability layout moves of tests (MG-1033)

**Feature Branch**: `round8/mg-1033-1035-testlayout` (group G8; spec folder
`specs/1033-mg-1033-capability-layout-moves-tests`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1033 (Round 8 F24-b, group G8, wave 2). Round 8 plan entry "#### MG-1033" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F24-AC04 (move: rename capability path, build and
test the affected tests, consumers updated and a mutant caught; a stale resource fails) in round8-master-plan.md
section 6. Files: `tests/**` moves. Shared files S7 (test registration lists) and S11 (repo checks registration).
Predecessors MG-1004 (disposition table), MG-1007 (capability catalog and taxonomy) and MG-1029 (the product move
method and its blocker rule), all merged into the group branch. MG-1030 moves `src/` files at the same time, so this
feature touches only `tests/` and its own check registration.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which folders form the first tranche? → A: The Round 7 studio command folders `tests/r7/{analysis_outputs,
  corpus,lab,plan,smf}` into `tests/cli/studio/<capability>` (lab and plan into a `check` subfolder because those folders already hold files), `tests/r7/theory_fixtures` into `tests/theory/fixtures`,
  and the Round 6 non-entry folders `tests/r6/{album_checks,audit,budget,multikey,recheck,revision,semantic_merge}`
  into `tests/album/checks`, `tests/ai/{audit,budget,multikey}`, `tests/orchestration/{recheck,revision}` and
  `tests/workspace/semantic_merge`; every other round-named folder is in the census with its reason.
- Q: Does the pins manifest count as a pinned record? → A: Yes. `tests/fixtures/pins-manifest.json` names files with
  their hashes and is regenerated only with a recorded reason, so a folder holding a file it names (for example
  `tests/r7/validity_sets`, `tests/r7/linux_qt`) does not move; the same holds for the disposition table
  (`tests/governance/dispositions.json`) and the stale-path allow list of MG-1029, which name mutation groups and
  allowed paths.
- Q: What exactly is compared in the before/after test list? → A: The sorted list of test names of the Release
  configuration (equal), and for each moved test its labels and every property except command-line arguments that
  name the moved file itself (those change by design and are listed); results are compared by running the moved tests
  in both trees.
- Q: Where is the move map kept and what does the stale check scan? → A: In a reviewed table
  `tests/governance/r8/test-moves.tsv` (old folder, new folder, capability); the check scans text files under
  `cmake/`, `tools/`, `tests/`, `scripts/`, `.github/`, `src/` and every `CMakeLists.txt`, and a reference is an old
  folder path followed by `/` or by a character that cannot continue a path.
- Q: How does the catalog keep the origin of moved tests? → A: One taxonomy row per new folder in
  `tests/governance/r8/catalog_taxonomy.tsv` with the new capability and the old origin (`r6` or `r7`) in the origin
  column.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tests found by capability, not by round (R8F24-AC04) (Priority: P1)

A maintainer looking for the tests of the studio `smf` command, the album checks or the provider budget looks under
the capability (`tests/cli/studio/smf`, `tests/album/checks`, `tests/ai/budget`) instead of guessing which round
(`tests/r6`, `tests/r7`) added them. Eligible round-named test folders move into capability folders. Every test keeps
its exact name, labels, properties and result, so nothing that selects tests by name changes.

**Why this priority**: the capability layout is the base for parameterization (MG-1034), the fixture work (MG-1035)
and dependency-aware selection (MG-1036); it is only acceptable if no test changes.

**Independent Test**: list the registered tests before and after the moves (name, labels and properties); the lists
are equal. Run every moved test before and after; the results are equal.

**Acceptance Scenarios**:

1. **Given** the registered test list of the Release configuration before the moves, **When** the moves are applied and
   the build is configured again, **Then** the list of test names is identical and every moved test keeps its labels,
   timeout, pass pattern and other properties.
2. **Given** the moved tests, **When** they are run before and after the moves, **Then** each has the same result.
3. **Given** a moved folder, **When** the old path is searched in the active files (build lists, tools, tests, scripts,
   CI), **Then** no active file names it.

---

### User Story 2 - A stale test path fails a check (R8F24-AC04 negative) (Priority: P1)

A developer who later adds a reference to a moved-away test path (for example copying an old include line) gets a
failing check that names the file, line and old path, instead of a configure error far away or a test that silently
reads nothing.

**Why this priority**: without the check the move is only correct today; the acceptance asks for a stale resource to
fail.

**Independent Test**: the check passes on the tree; its self-test plants an active file naming an old path (must fail),
an allowed historical mention (must pass) and a move whose new path is missing (must fail).

**Acceptance Scenarios**:

1. **Given** the moved tree, **When** the stale test-path check runs, **Then** it passes and prints the number of moves
   and references checked.
2. **Given** a planted active file that names a moved-away path, **When** the check runs, **Then** it fails and names
   the file, the line and the old path.
3. **Given** a move whose new folder does not exist, **When** the check runs, **Then** it fails and names the move.
4. **Given** a planted mutant in a moved test's source (for example its expected value changed), **When** the moved test
   runs, **Then** it fails (the moved test is really built and run from its new place).

---

### User Story 3 - Blocked folders stay and are listed (Priority: P2)

A reviewer can see which round-named test folders did not move and why: pinned by a record, owned by an experiment
entry that MG-1035 or F31 handles, or left for a later move with a named reason.

**Why this priority**: the move must not edit frozen or pinned records; the reviewer needs the census to plan the
rest.

**Independent Test**: the evidence holds one row per round-named test folder with its disposition (moved, blocked with
the naming record, entry folder left for F31/F25, later move with reason).

**Acceptance Scenarios**:

1. **Given** every folder under `tests/r6` and `tests/r7`, **When** the census is read, **Then** each folder has exactly
   one disposition and every blocked folder names the record that pins it.

### Edge Cases

- A test script finds its data with a path relative to its own folder: the data moves with it (whole-folder moves).
- A test source or script names its own old path in a comment or a usage message: it is an active file and is updated.
- A tool names the old folder as a prefix (for example the Linux dev-only check names `tests/r7/linux`): the folder it
  names is either not moved or the tool is updated in the same change and its self-test still passes.
- The capability catalog derives the capability and origin of a test from its registration file: a moved registration
  file keeps its origin (`r6` or `r7`) through a taxonomy row, so the catalog does not lose provenance.
- A destination folder already holds files: no file is overwritten; a move with a name clash is not made.
- An old path appears only in history (`specs/`, `docs/`, ledger notes): not edited, not a stale reference.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Eligible round-named test folders MUST move into capability folders as whole folders, by version-control
  moves only, with no content change other than path references; the move map (old folder, new folder, capability)
  MUST be in the evidence.
- **FR-002**: Every registered test name MUST stay identical: the Release test list before and after MUST be equal, and
  every moved test MUST keep its labels and properties; any rename is a separate recorded relabel and none is made
  here.
- **FR-003**: Every moved test MUST give the same result before and after, shown by running the moved tests in both
  trees.
- **FR-004**: Every active reference to a moved path (build lists, tools, tests, scripts, CI, product sources; comments
  included; the full `tests/...` form and the form relative to the tests folder after a build variable, such as
  `${CMAKE_CURRENT_SOURCE_DIR}/r6/multikey`) MUST be updated in the same change; `specs/`, `docs/` and the ledger are history and MUST NOT be edited.
- **FR-005**: A folder named by a frozen or pinned record (pins manifest entry, freeze, deviation, seal or registration
  path, a research-owned checked guide under `docs/lab/reference/`, the recorded-archives list) MUST NOT move; it MUST
  be listed with the naming record.
- **FR-006**: Per-experiment entry folders (`tests/r6/eNN`) and their shared runners MUST NOT move here; they are
  listed for F31 and MG-1035.
- **FR-007**: A stale test-path check MUST fail when an active file names a moved-away path (either form of FR-004; a
  different folder with the same tail, such as `tests/fixtures/r7/smf`, is not a reference), when a move's new folder is
  missing or when a moved-away old folder still exists, and pass otherwise; it MUST have a self-test with planted cases and be registered under the governance
  label.
- **FR-008**: The capability catalog (MG-1007) MUST keep each moved test's origin through a taxonomy row per new folder; the capability of a moved test MAY
  change to its new capability and every such change MUST be listed.
- **FR-009**: The change MUST NOT touch product sources under `src/`, the recorded fixture archives or any file under
  `out/` or `.autonomy/evidence`.
- **FR-010**: Any file walk added by the check MUST skip `.git`, `.claude`, `build`, `node_modules`, the root `out`
  folder and any `r6-holdout*` folder (any case) before descending.

### Key Entities

- **Move map**: one row per moved folder: old path, new path, capability, number of files.
- **Folder census**: one row per round-named test folder: disposition and reason or naming record.
- **Stale reference**: an active file line naming an old path of the move map.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of registered test names are identical before and after (0 added, 0 removed).
- **SC-002**: 100% of moved tests give the same result before and after.
- **SC-003**: 0 active references to moved-away paths remain; the planted stale reference is caught in 100% of
  self-test runs.
- **SC-004**: 100% of round-named test folders have one recorded disposition.
- **SC-005**: 0 frozen, pinned or history files are edited.

## Assumptions

- The first tranche moves the Round 7 studio command test folders and small Round 6 non-entry folders that no pin,
  disposition table or shared harness names; the rest is listed in the census for later moves.
- Test names already carry `r6_`/`r7_` prefixes; they stay (FR-002); renames would be a separate relabel.
- The test list is taken from the agent Release build of the slot (no full test run; the moved tests and the
  governance tests are run).
- Build-time and test-time timing comparisons are not part of this feature.
