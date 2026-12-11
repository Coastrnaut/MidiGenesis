# Feature Specification: Tools, tests and research-tools build option split (MG-1013)

**Feature Branch**: `round8/mg-1011-1014-buildci`

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1013 (Round 8 F27-C, R8F27-AC01 core only, AC02 oracle warnings, AC03 incremental,
AC06 FP flags). Build option split: tools usable without the test tree, research tools behind their own option, both
default ON so the default target set and flags are unchanged; tests need both. Core-only configuration checked in two
binary dirs. Oracle targets get the project warning level without any product link. Incremental graph check on a
planted project, using the MG-1006 dependency graph. FP flag check covers the new option blocks. Paid program split is
MG-1081 (out of scope)."

Sources: master plan R8F27-AC01, AC02, AC03, AC06 (round8-master-plan.md §6.2 on round8/integ); planning note
F27-speed-first-build-ci-tiers.md §2 (build graph facts), §4 P6, §7, §9 on round8/plan-f27-f06; allocation draft row
MG-1013 (S5 after MG-1012, S6 first). Predecessor MG-1006 (dependency graph, `mg_repo_check dep-graph`) is done (lead,
2026-12-09) and merged into this branch.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Where do the new checks run? → A: build.core_only (configure level), build.oracle_warnings and
  build.incremental_graph are registered in tests/build.cmake for every preset that builds tests; the core-only
  full-build mode is not registered by default (manual, later the extended tier of MG-1014).
- Q: How is "Python absent" produced without touching the machine's Python? → A: configure with
  `-DCMAKE_DISABLE_FIND_PACKAGE_Python3=ON -DCMAKE_DISABLE_FIND_PACKAGE_Python=ON` and no Python3_EXECUTABLE; PATH and
  installed Pythons are not changed.
- Q: How is the documentation tree made absent? → A: the check copies the source inputs a core configure needs
  (top-level CMakeLists.txt and CMakePresets.json, cmake/, include/, src/, tools/, plugins/, tests/oracles/) into its
  work directory, without docs/, and configures that copy; the real tree is never renamed or edited.
- Q: Which warning set do oracles get, and what if an oracle source already warns? → A: the product's warning level
  and warnings-as-errors setting through a warning-only helper shared with mg_apply_flags (no product link, include
  or define); an existing oracle warning is fixed in the oracle source, never silenced with a new suppression.
- Q: What does the incremental check compare? → A: Ninja dry-run plans (`ninja -n` output lines naming outputs) on the
  planted project, compared to hand-written expected output sets; the dependency-graph query uses the build's
  compile_commands.json and the `dep-graph --changed` verdict; no timing is taken (timing is R8F28-AC02, MG-1008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Governance and evidence tools without the test tree (Priority: P1)

A developer or CI job needs the ledger tool (mg_ledger), the repository checker (mg_repo_check) and the evidence tool
(mg_evidence) but not the 1,200-file test tree. Today the tools folder is added only when tests are built, so these
tools cannot be built alone. With the split, a configuration with tests off still builds the tools, and the research
tools can be turned off on their own for a product-only build.

**Why this priority**: CLAUDE.md asks every session to run mg_ledger; the evidence tool is the freeze and record tool.
Tying them to the test tree makes every tools build pay for the whole suite.

**Independent Test**: configure with tests off and tools on; the target list contains mg_ledger, mg_repo_check,
mg_job_run and mg_evidence and no test runner; configure with research tools off; mg_evidence is absent and the product
targets are unchanged.

**Acceptance Scenarios**:

1. **Given** the default options, **When** the project is configured, **Then** the set of build targets and every
   target's compile and link options are the same as before this feature (no change to default build outputs).
2. **Given** tests off and tools on, **When** configured, **Then** the tool targets exist and no target from the test
   tree exists.
3. **Given** research tools off and tests off, **When** configured, **Then** mg_evidence and mg_evidence_poll are
   absent and the other tools and all product targets exist.
4. **Given** tests on and tools off (or research tools off), **When** configured, **Then** configure stops with a
   message naming the option the tests need.

---

### User Story 2 - Core-only build is usable (R8F27-AC01) (Priority: P1)

A person builds with Qt off, tests off, no Python and no documentation tree. The Qt-free core and the evidence and
ledger tools must configure and build, the tool paths must point inside the binary directory that was configured, and
this must hold in two different binary directories.

**Why this priority**: AC01 is the core-only acceptance item; the reproduction track and Linux/macOS developers need a
core build that does not depend on Qt, Python or docs.

**Independent Test**: the core-only check configures a core-only build in two binary directories with Python disabled
and checks the target lists and tool paths; with the documentation tree hidden it reports each configure-time read of
documentation files.

**Acceptance Scenarios**:

1. **Given** Qt off, tests off and Python disabled, **When** configured in binary dirs A and B, **Then** both configure,
   both list mg_core, mg_ledger and mg_evidence, and each tool path lies under its own binary dir (never the other one).
2. **Given** the same configuration without the documentation tree, **When** configured, **Then** every configure-time
   read of a documentation file is reported by path; the check passes only if each reported path is on the declared
   pending list owned by MG-1018 (design tokens and icons move to resources/), and fails on any other path.
3. **Given** the full-build mode, **When** run, **Then** mg_core, mg_ledger and mg_evidence build in both binary dirs
   and each built tool prints its usage line with its documented exit code (mg_evidence 0, mg_ledger 2 = usage).

---

### User Story 3 - Oracle programs keep the project warning level (R8F27-AC02) (Priority: P2)

Independent oracle programs (tests/oracles) recompute product results with their own code. Today they compile without
the project warning level. They must compile with the same warning level and warnings-as-errors setting as the
product, without linking or including any product code to get it.

**Why this priority**: an oracle with silent warnings can hide the same class of defect the product warnings catch.

**Independent Test**: a planted oracle source with a warning fails to build with warnings as errors; a clean planted
oracle builds; a planted oracle that links a product library is still refused by the independence check.

**Acceptance Scenarios**:

1. **Given** a planted oracle with an unused local variable, **When** built with warnings as errors, **Then** the build
   fails and the log names the warning.
2. **Given** a clean planted oracle, **When** built, **Then** it builds and its link closure names no product library.
3. **Given** a planted oracle that links a product library, **When** the independence check runs, **Then** it is
   refused (existing check, still in force).

---

### User Story 4 - Incremental rebuild graph is correct (R8F27-AC03) (Priority: P2)

A developer edits one file. Only the targets that depend on it may rebuild, and a stale output must be detected, never
treated as up to date. Research-tool sources must not reach any product target.

**Why this priority**: the option split is only worth having if editing a research tool never rebuilds the product.

**Independent Test**: a planted Ninja project of a leaf library, a shared header and two programs: touching the leaf
source plans exactly its dependent outputs; removing an output plans its rebuild (stale detected); the dependency
graph query for a changed research-tool source names no product target.

**Acceptance Scenarios**:

1. **Given** the planted project built once, **When** one leaf source is touched, **Then** the dry-run plan lists
   exactly the expected outputs (the leaf object, its library and the programs that link it) and nothing else.
2. **Given** the planted project built once, **When** one program output is deleted, **Then** the dry-run plan lists
   that program (stale output detected); **And** a no-change dry run plans nothing.
3. **Given** the build's compile command list, **When** the dependency graph is queried for a changed source under
   tools/evidence, **Then** the affected targets are research tools only (mg_evidence_lib, mg_evidence,
   mg_evidence_poll or their tests), never mg_core or a product program.

---

### User Story 5 - Unsafe floating-point flags stay out (R8F27-AC06) (Priority: P3)

The new option blocks (tools, research tools, oracle warnings, MG-1012 repro block) must not add a floating-point flag
that changes results. The existing check (governance.r7_fp_flags) must catch an unsafe flag placed in any of them.

**Independent Test**: planted copies of the new blocks with `/fp:fast` or `-ffast-math` are refused by the FP flag
check; the clean files pass.

**Acceptance Scenarios**:

1. **Given** a planted tree where the oracle-warning block adds `-ffast-math`, **When** the FP flag check runs,
   **Then** it fails naming that file.
2. **Given** a planted tree where the tools block adds `/fp:fast`, **When** the FP flag check runs, **Then** it fails.
3. **Given** the real tree, **When** the FP flag check runs, **Then** it passes (determinism notes unchanged:
   /fp:precise on MSVC, -ffp-contract=off on GCC/Clang, oracles included).

### Edge Cases

- MIDIGENESIS_BUILD_QT on with tests off: product and tools build; no Qt test runner is created.
- Research tools off but a script asks for mg_evidence: the build has no such program; MG_EVIDENCE is not set for any
  test (tests are off) and nothing falls back to another tree.
- Python absent: configure must not require Python for core, tools or research tools; tests (off) are the only Python
  users.
- libxml2 absent: mg_musicxml_xsd is skipped as today (not a failure of the split).
- A cache configured before this feature: the new options appear with their default ON values; nothing changes.
- The pending documentation reads (design tokens, icons) disappear when MG-1018 lands; the pending list then becomes
  empty and the docs-absent check becomes strict with no edit to its logic.
- The paid program (real_validation inside mg_qt_tests) is untouched: its move is MG-1081.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The build MUST provide an option MIDIGENESIS_BUILD_TOOLS (default ON) that adds the development tools
  (mg_repo_check, mg_ledger, mg_job_run, mg_musicxml_xsd when libxml2 is found) independently of
  MIDIGENESIS_BUILD_TESTS.
- **FR-002**: The build MUST provide an option MIDIGENESIS_BUILD_RESEARCH_TOOLS (default ON) that adds the research
  tools (mg_evidence_lib, mg_evidence, mg_evidence_poll); it has effect only when MIDIGENESIS_BUILD_TOOLS is ON.
- **FR-003**: With the default options, the configured target set and each target's compile and link options MUST be
  identical to the configuration before this feature, except the oracle warning options of FR-006 on oracle targets
  (which are not shipped in the release folder). The 46 release-folder files' build inputs are unchanged.
- **FR-004**: Configure MUST stop with a message naming the missing option when MIDIGENESIS_BUILD_TESTS is ON and
  MIDIGENESIS_BUILD_TOOLS or MIDIGENESIS_BUILD_RESEARCH_TOOLS is OFF.
- **FR-005**: A core-only check (build.core_only) MUST configure Qt off, tests off, Python disabled in two different
  binary directories and verify: both configure; mg_core, mg_ledger and mg_evidence targets exist in both; each tool's
  output path lies under its own binary directory; no test-tree target exists. It MUST also configure once with
  MIDIGENESIS_BUILD_RESEARCH_TOOLS OFF and require mg_evidence and mg_evidence_poll absent and mg_ledger present.
- **FR-005a**: The core-only check MUST also configure from a source copy without docs/ and report every configure
  failure or read of a documentation path; it passes only when each such path is on the pending list
  `docs/lab/engineering/rounds/round3/design/tokens.json`, `docs/lab/engineering/rounds/round3/design/icons/` and
  `docs/lab/engineering/rounds/round4/ux/ia-catalogue.json` (owner MG-1018: tokens, icons, IA catalogue), and fails on
  any other documentation dependency. The same list also bounds every docs/ file among the core configure's recorded
  inputs (file reads and configure dependencies, so a silently empty icon glob is still seen). The list is stated in
  one place in the check.
- **FR-005b**: The core-only check MUST offer a full-build mode that builds mg_core, mg_ledger and mg_evidence in both
  binary directories and runs each tool's no-argument usage or self check; this mode is not part of the default CTest
  registration (its tier is set by MG-1014).
- **FR-006**: Every oracle target (mg_add_oracle_target) MUST compile with the project warning level (MSVC /W4,
  GCC/Clang -Wall -Wextra) and, when MIDIGENESIS_WARNINGS_AS_ERRORS is ON, warnings as errors, without linking or
  including any product target, header or flag helper that carries product code.
- **FR-007**: A check (build.oracle_warnings) MUST build a planted project that uses the oracle function: a planted
  oracle with a warning fails, a clean planted oracle builds; and governance.oracle_independence keeps refusing the
  planted product link.
- **FR-008**: A check (build.incremental_graph) MUST build a planted Ninja project and verify the dry-run plan after a
  touched leaf source (exactly the expected outputs), after a deleted output (that output planned) and with no change
  (nothing planned).
- **FR-009**: The same check MUST query the MG-1006 dependency graph (`mg_repo_check dep-graph`) of the build under
  test for a changed tools/evidence source and fail if any affected target is not a research tool or its test.
- **FR-010**: A check MUST run governance.r7_fp_flags' script on planted trees in which the new blocks (tools,
  research tools, oracle warnings, MG-1012 repro block) carry `/fp:fast` or `-ffast-math`, and require refusal; the
  real tree must pass.
- **FR-011**: No test, script or check of this feature reads out/r6-evidence, out/r6-holdout, the freeze worktree or the
  bin-root; planted projects live under the test's work directory.
- **FR-005c**: Python absence MUST be produced by disabling the Python package lookup at configure time; the source
  copy for the docs-absent run MUST contain only the inputs named in the Clarifications.
- **FR-012**: Evidence: the feature report lists the configure/build logs of the core-only check (both binary dirs),
  the oracle-warning and incremental-graph logs, the FP planted-tree log and the targeted test results.

### Acceptance traceability

| Acceptance item | Requirements | Check |
|---|---|---|
| R8F27-AC01 core only | FR-001, FR-002, FR-004, FR-005, FR-005a, FR-005b | build.core_only (two binary dirs; docs-absent pending list) |
| R8F27-AC02 oracle warnings | FR-006, FR-007 | build.oracle_warnings, governance.oracle_independence |
| R8F27-AC03 incremental | FR-008, FR-009 | build.incremental_graph (timing part is R8F28-AC02, MG-1008) |
| R8F27-AC06 FP | FR-010 | build.option_split_fp (planted), governance.r7_fp_flags |

### Key Entities

- **Option set**: MIDIGENESIS_BUILD_TOOLS, MIDIGENESIS_BUILD_RESEARCH_TOOLS (new), with MIDIGENESIS_BUILD_QT,
  MIDIGENESIS_BUILD_TESTS, MIDIGENESIS_WARNINGS_AS_ERRORS (existing).
- **Pending documentation list**: the documentation paths a core configure may still read until MG-1018.
- **Planted project**: a small CMake project created under the test work directory (leaf library, shared header, two
  programs, oracle sources).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With default options, 0 differences in the configured target list and per-target options against the
  pre-feature configuration, oracle warning options excepted.
- **SC-002**: A tests-off, Qt-off, Python-off configuration succeeds in 2 of 2 binary directories with the 3 named tools
  present and 0 test-tree targets.
- **SC-003**: 100% of planted negatives are refused: warning oracle, product-linked oracle, missing dependent in the
  incremental plan, stale output, 2 unsafe FP flags, research change reaching a product target.
- **SC-004**: 0 documentation reads outside the pending list in the docs-absent configure.

## Assumptions

- MG-1018 owns moving design tokens and icons out of docs/; until it lands the docs-absent check accepts exactly those
  two paths and reports them.
- Oracle executables are test programs, not release-folder files, so their new warning options do not touch the
  release folder or the frozen build.
- The full core-only build is expensive (two mg_core builds) and is run by the agent once for evidence and later by the
  extended tier (MG-1014); the default CTest registration is configure-level.
- The planted projects use the build's own C++ compiler and Ninja (as governance.r8_dep_graph_fixture does); a host
  without Ninja reports the check as not run (skipped), never passed.
- The paid program split (real_validation out of mg_qt_tests) is MG-1081 after X06.
