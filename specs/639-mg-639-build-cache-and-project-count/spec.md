# Feature Specification: MG-639 Build cache and project count

**Feature Branch**: `feat/mg-639-build-cache` (spec directory `639-mg-639-build-cache-and-project-count`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-639 Build cache and project count: Use a compiler cache (sccache) when one is installed, never downloaded by the build, and fewer CMake projects for the test runners, comparing the Release ctest time with the earlier 500 s baseline. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Clean and incremental build times before and after are measured and recorded; the gate and CI stay green; no behavior change. Preserve existing functionality and approved Round 4 decisions."

## Background

The Round 4 handoff (docs/round4/handoff.md, future backlog item 5) lists two build proposals not yet taken: a
compiler cache and a further reduction of the number of build projects, because each test program is still its own
project, and asks to compare the Release test-suite time of the consolidated test runners with the earlier 500 s
baseline. The song-craft register (docs/round5/research/song-craft-register.md, MG-639 row) cites the compiler cache
documentation (S1123) and the build-system pages on compiler launchers (S1124) and embedded debug information
(S1125), and records the open limitation that the launcher mechanism is documented for Makefile and Ninja generators
only, while the project's presets use the Visual Studio generator.

Commit 48614f65 consolidated 732 test and check programs into three runner executables; each program is still built
as its own project. On the Qt build every such project additionally carries two Qt code-generation helper projects,
including the programs that never use Qt or never need generated meta-object code.

**Predecessor divergence**: MG-638 is the plan's predecessor and is not started. This feature does not depend on it:
it changes only the build description, a measuring script and documentation, and no product behaviour.

## Clarifications

### Session 2026-12-03 (lead scope addition and build policy)

- Q: /MP or MSBuild Multi-ToolTask for parallel compile within a project? → A: Multi-ToolTask with
  EnforceProcessCountAcrossBuilds: one compiler process per file with unchanged options (MSBuild adds /FS itself for a
  shared /Zi PDB), one limit across projects and MSBuild instances on the host, no /m x /MP oversubscription; Ninja
  and a compiler cache are unaffected.
- Q: How are the timings taken after the lead's policy change to -j 8 at below-normal priority? → A: All compared
  before/after pairs are re-measured under that policy; the earlier -j 16 normal-priority before run is kept for
  reference only. The before tree is a local clone at 0d8d4a91 inside the slot's ignored build directory so the slot
  can be edited meanwhile.

### Session 2026-12-03

Answered autonomously with documented, reversible defaults (owner rule: work autonomously); no owner approval is
claimed and none is needed (no spend, no publication, no destructive operation).

- Q: How should "fewer projects for the test runners" be achieved when every program must stay its own target for the
  unchanged registration calls? → A: Remove the two Qt code-generation helper projects from every test program that
  does not need them (Qt-free programs, the runners, Qt programs that did not request generation); keep one project
  per program. Grouping programs into shared projects is rejected: a program name must remain a real target that
  accepts per-program compile definitions, options and links, and every such target is its own Visual Studio
  project, so grouping would require changing the helpers' contract that other branches use.
- Q: What happens when a compiler cache is found but the generator is Visual Studio (the default presets and CI)? →
  A: It is not used; the status reads unsupported-generator and the configure output says the cache works with the
  Ninja or Makefile generators (S1124). No unverified tool-path substitution for MSBuild is attempted.
- Q: How are timings measured fairly on a host shared with other agents? → A: Fresh build directories per label,
  the same preset, the same job count (-j 16 at first, superseded by the lead's -j 8 below-normal policy in the
  session above), the same steps in the same order; every step records CPU load (mean, max) and concurrent
  cl/link/MSBuild process counts sampled every 10 s; the report states the load and leaves the idle-machine
  comparison with the 500 s baseline to the lead.
- Q: Which incremental builds are measured? → A: A no-op rebuild, a touched test source (one program recompiles, one
  runner relinks) and a touched core source (core library recompiles one file, every dependent relinks).
- Q: Where do timing results persist? → A: JSON plus raw step logs under `.autonomy/evidence/MG-639/<stamp>-before`
  and `-after`; build directories used for measurement are removed afterwards (they are gitignored, owned by this
  feature and not the slot's warm trees). Owner blockers: none.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Developers and agents get faster builds with identical results (Priority: P1)

A developer, a build agent in a warm slot, the lead's gate and CI build the whole project. After this feature the
build contains fewer projects, so clean, no-op and incremental builds spend less time on per-project overhead, while
the produced programs, the test list and every test outcome stay exactly the same.

**Why this priority**: Build and gate time is the main throughput limit of the parallel engineering process.

**Independent Test**: Configure the before and after source trees in fresh build directories; compare project counts,
the full list of registered tests and the runners' program lists; build and run the full Release suite and the
Qt-free core suite on the after tree.

**Acceptance Scenarios**:

1. **Given** the source tree before and after this feature, **When** both are configured with the same preset,
   **Then** the after tree has fewer build projects and the list of registered tests (names and count) is identical
   apart from the feature's new `build.*` checks.
2. **Given** the after tree, **When** the Release suite and the Qt-free core Release suite run, **Then** they pass
   with the same tests as before (any failure is shown to be pre-existing or host load, never caused by this feature).
3. **Given** a test program that needs Qt meta-object code generation, **When** it is built after this feature,
   **Then** it still gets that code generation.
4. **Given** a developer adds a test program that needs meta-object code generation without asking for it, **When**
   the project is configured, **Then** configuration stops with a message that names the program and the fix.

---

### User Story 2 - A compiler cache is used when, and only when, it is installed (Priority: P2)

A developer who has installed the compiler cache on their machine and builds with a generator that supports compiler
launchers gets cached compilation automatically. A machine without it (this host, CI) builds exactly as before. The
build never downloads, installs or updates any tool.

**Why this priority**: Repeated clean builds are frequent in the agent workflow; the cache is free when present but
must never change a machine without it.

**Independent Test**: Run the cache detection in each situation (disabled, absent, present with a supported
generator, present with the Visual Studio generator, a launcher already chosen by the user) and check the decision
and status it reports; check the real configured trees report "absent" on this host.

**Acceptance Scenarios**:

1. **Given** no compiler cache is installed, **When** the project is configured, **Then** no launcher is set, the
   status reads absent, and the build is unchanged.
2. **Given** a cache is installed and the generator supports launchers, **When** configured, **Then** compilation goes
   through the cache and cached configurations use embedded debug information, and the status names the program.
3. **Given** a cache is installed but the generator is Visual Studio, **When** configured, **Then** the cache is not
   used and the status says why (unsupported generator).
4. **Given** the developer disables the cache option or has set their own launcher, **When** configured, **Then** the
   project does not override that choice.

---

### User Story 3 - The lead can see measured before and after timings (Priority: P2)

The lead and the owner read recorded clean, no-op and incremental build times and the Release test-suite time before
and after the change, each with the host conditions under which it was measured, and can rerun the same measurement on
an idle machine to compare with the earlier 500 s baseline.

**Why this priority**: The acceptance requires measured and recorded timings; the host is shared by several agents, so
numbers without conditions would mislead.

**Independent Test**: Run the measuring script for both presets before and after; check the recorded files contain
every step with exit code, wall time, CPU load and concurrent compiler process counts, and the source revision.

**Acceptance Scenarios**:

1. **Given** a fresh build directory, **When** the measuring script runs, **Then** it records configure, clean build,
   no-op build, two incremental builds, test listing and full test time with host conditions per step.
2. **Given** the script is pointed at a preset's own build tree, or its configure step at a directory that already
   holds a configured tree, **When** it starts, **Then** it refuses.
3. **Given** the recorded timings were taken on a loaded host, **When** they are reported, **Then** the report says so
   and leaves the idle-machine comparison with the 500 s baseline to the lead.

### Edge Cases

- A test program in the Qt-free runner can never need meta-object generation; it gets none.
- A Qt program whose sources contain meta-object macros but did not ask for generation: configuration fails with a
  clear message instead of a late link error.
- The cache program exists but is not executable or is a stub: detection only locates it; it never runs it at
  configure time.
- The user sets their own compiler launcher or debug-information format: the project keeps the user's values.
- CI runs the Visual Studio 2022 generator without the cache: no launcher and no debug-format change; the only
  difference is parallel compile within projects (FR-014), which the VS 2022 MSBuild supports, and which changes no
  compiler option.
- Other branches add test registrations with the same helper calls: their registrations keep working unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The build MUST locate a compiler cache only among programs already installed on the machine (search
  path or an explicit path given by the developer) and MUST NOT download, install or update any tool.
- **FR-002**: The compiler cache MUST be used only when found, when its option is enabled (default enabled), when the
  generator supports compiler launchers, and when the developer has not set a launcher of their own.
- **FR-003**: When the cache is used with the Microsoft compiler, configurations with debug information MUST use
  embedded debug information unless the developer chose a format; when the cache is not used nothing changes.
- **FR-004**: The build MUST record one cache status (disabled, absent, unsupported generator, user launcher, active)
  and print it during configuration.
- **FR-005**: Test programs MUST NOT get Qt meta-object code generation unless they request it; programs that do not
  link Qt and the three runner executables MUST never get it.
- **FR-006**: Configuration MUST fail with a message naming the program and the fix when a Qt test program without
  code generation has sources that contain meta-object macros or include generated meta-object files.
- **FR-007**: The registration helpers' call signature (`mg_test_program(<runner> <name> <sources>...)` and the
  follow-up per-program calls) MUST stay unchanged, and each program's compile definitions, options and code
  generation MUST stay scoped to that program.
- **FR-008**: The set of registered tests (names and count) and each runner's program list MUST be identical before
  and after the change, apart from the feature's own new checks (`build.compiler_cache`, `build.autogen_guard`, and with the Visual Studio
  generators `build.parallel_compile`);
  the produced product programs MUST behave identically.
- **FR-009**: A measuring script MUST time configure, clean build, no-op build, incremental builds (a touched test
  source, a touched core source, a touched `include/midigenesis/mgl/ast.h`), the test listing and the test run of a
  preset in a fresh build directory at below-normal priority, refuse a preset's own build tree or a directory that
  already holds a configured tree, and record host load and concurrent compiler processes with every timing.
- **FR-010**: Before and after timings and project counts for the full and the Qt-free core presets MUST be recorded
  under the feature's evidence directory, with the source revision and the stated limitations.
- **FR-011**: The developer documentation MUST describe the cache option, its statuses, the generator limitation, the
  debug-information implication and how to rerun the measurement.

- **FR-012**: The feature MUST NOT change any runtime surface: song workspace, locks and revisions, durability and
  checkpoints, provider consent and budget, privacy, network behaviour, keyboard access and other UI behaviour stay
  exactly as before (proved by the unchanged test list and passing suites); configuration MUST NOT execute the found
  cache program or open any network connection.
- **FR-013**: The timing records MUST be kept as raw evidence (per-step logs and JSON) and the summary MUST state the
  host load, the concurrency and that the idle-machine comparison with the 500 s baseline remains open for the lead.

- **FR-014** (lead scope addition, 2026-12-03): With the Visual Studio generators the files of one project MUST
  compile in parallel (MSBuild Multi-ToolTask) under one process limit that holds across projects and builds,
  configurable (`MIDIGENESIS_VS_COMPILE_PROCESSES`) and opt-out (`MIDIGENESIS_VS_PARALLEL_COMPILE`), without changing
  the compile options (compatible with a compiler cache and with /Z7 or /Zi).
- **FR-015** (lead scope addition): Cold Release, the `mg_core` critical path (cold, Multi-ToolTask on vs off) and an
  incremental rebuild after touching `include/midigenesis/mgl/ast.h` MUST be measured before and after with load
  conditions, under the lead's build policy of 2026-12-03 (`-j 8`, below-normal priority). Owner rule 2026-12-03: no
  Debug core build anywhere outside CI, so the cold Debug measurement is replaced by the Release `mg_core` critical
  path and left to CI/the lead.
- **FR-016**: Targets that link no Qt anywhere in the tree (not only test programs) MUST NOT get Qt code generation.
  The Qt-free core tree stays Qt-free: the new build checks are CMake scripts that need no Qt and run in the core
  presets too.

### Non-goals

- Installing, downloading or vendoring a compiler cache; a remote or shared cache.
- Changing the generator of the presets, CI or the gate.
- Merging per-program projects into grouped projects (would change the registration helpers' contract; see
  Clarifications).
- Changing compiler flags, optimisation or any test content.

### Key Entities

- **Compiler cache status**: one value per configured tree saying whether and why the cache is used.
- **Timing record**: per preset and label, the source revision, project counts, and per step the command, exit code,
  wall time and host conditions.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The full build tree has at least 20% fewer projects than before (counted as the `.vcxproj` entries of the
  generated solution file), and the Qt-free core tree has no more
  projects than before.
- **SC-002**: The runner program lists are byte-identical before and after, and the registered test list is identical
  once the feature's new `build.*` checks are removed from the after list.
- **SC-003**: The full Release suite and the Qt-free core Release suite pass on the after tree (or every failure is
  shown to be pre-existing or host load).
- **SC-004**: Clean, no-op and incremental build times and the Release suite time are recorded before and after for
  both presets, each with host conditions.
- **SC-005**: The cache detection test covers all five statuses and passes; the real trees report absent on this host.

## Assumptions

- The machine is shared with about six concurrent agent builds; timings are comparable only as before/after pairs
  taken under similar recorded load, and the idle-machine comparison with the 500 s baseline remains for the lead.
- No compiler cache is installed on this host; the present path is tested with a clearly labelled stub only.
- CI keeps green because nothing changes there without a cache except the MSBuild scheduling of FR-014, and the code
  generation decisions are identical for every program that needs them.
