# Feature Specification: Build guide commands checked for existence (MG-3784)

**Feature Branch**: `feat/g-docs-2` (group branch; spec folder `specs/3784-mg-3784-docs-build-guide-commands-checked`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-3784 (user documentation, operator: guard - build guide commands checked; split from
MG-1856 under cycle-time rule 7 and owner decision 322). AC-1: Every cmake or ctest command in the build guide names only
presets, targets and options that exist, and carries a host tag; a planted unknown preset fails the check. Test
docs.build_guide_commands_exist [fail: A documented build command names a preset or target that does not exist and the
check passes.] Lead decision (reversible): build commands are checked for existence of the presets, targets and options
they name, not run, because running them builds the product."

**Background**: the build guide (`docs/guides/build.md`) tells an operator how to configure, build, test, install and
package MidiGenesis with CMake and CTest, and how to run the repository's CMake scripts (gate, package check, campaign,
lab drop). Nothing checks that the presets, targets, scripts and options it names still exist, and nothing says which
computer a block is for. A renamed preset would leave the guide silently wrong.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: Which programs count as build commands? → A: `cmake`, `ctest` and `cpack` (cpack reads the CMake package
  configuration), also when an environment assignment such as `QT_QPA_PLATFORM=offscreen` comes first.
- Q: What must exist for each kind of argument? → A: `--preset NAME` a preset of the matching kind (configure for
  `cmake --preset`, build for `cmake --build --preset`, test for `ctest --preset`, workflow for
  `cmake --workflow --preset`); `--target NAME` a target the CMake files define; `-P FILE` a file in the repository;
  `-DNAME=...` with `-P` a variable the script reads, and without `-P` a variable some CMake file of the project reads.
  Paths under the build folder (`--install DIR`, `--config build/...`) are made by a build and are not checked.
- Q: Are commands inside comments (`# or: cmake --preset ...`) checked? → A: Yes; a comment that offers another command is
  still a command the operator copies.
- Q: Which host do the PowerShell blocks name when their CMake scripts are portable? → A: `host=windows`: the block is
  written in PowerShell syntax (paths, `$revision = ...`) and the Windows presets; the shell block for Linux names linux.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The build guide's commands name things that exist (Priority: P1)

An operator copies a cmake, ctest or cpack command from the build guide. Every preset, target, script and option it names
exists in the repository, and the block says which computer it is for.

**Why this priority**: it is the acceptance: a copied build command must not fail on a name that no longer exists.

**Independent Test**: `docs.build_guide_commands_exist` passes on the committed guide and prints how many blocks,
commands and names it checked.

**Acceptance Scenarios**:

1. **Given** the build guide, **When** the check runs, **Then** every block with a build command carries a host tag and
   every named preset, target, script and option exists; it reports 0 defects.
2. **Given** a block written for Linux (`linux-gcc` presets), **When** the operator reads it, **Then** its host tag names
   linux.

### User Story 2 - A wrong name is refused (Priority: P1)

A maintainer renames a preset or adds a command with a typo. The check fails and names the line.

**Why this priority**: the ledger's failing case.

**Independent Test**: the self-test plants an unknown preset, an unknown target, a missing script, an unknown script
option and a block without a host tag in a small tree, and sees each reported.

**Acceptance Scenarios**:

1. **Given** `cmake --preset no-such-preset` in a block, **When** the check runs, **Then** it reports `PRESET` for that
   line and exits 1.
2. **Given** an unknown target, a missing `-P` script, an option the script never reads, or a block without `host=`,
   **When** the check runs, **Then** it reports `TARGET`, `SCRIPT`, `OPTION` or `HOST`.

### Edge Cases

- A command is never run; the check reads files only and starts no process.
- A build-folder path (made by a build) is not checked.
- A preset of the wrong kind (a build preset given to `cmake --preset`) is a `PRESET` defect.
- Lines with other programs (git, PowerShell assignments) in a build block are ignored.
- When the guide or `CMakePresets.json` cannot be read or parsed, the check stops with exit 2 (an error, not a pass).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every fenced block of `docs/guides/build.md` containing a `cmake`, `ctest` or `cpack` command (also in a
  comment, also after environment assignments) MUST carry `host=` naming one or more of windows, linux, macos (`HOST`).
- **FR-002**: Every `--preset NAME` MUST name a preset of the kind its command uses in `CMakePresets.json` (`PRESET`).
- **FR-003**: Every `--target NAME` MUST name a target that some `CMakeLists.txt` or `*.cmake` file of the repository
  defines with `add_executable`, `add_library` or `add_custom_target`, or one of CMake's own targets (`all`, `install`,
  `clean`, `test`, `package`) (`TARGET`).
- **FR-004**: Every `-P FILE` MUST name a file of the repository (`SCRIPT`), and each `-DNAME=` given with it MUST be a
  variable the script (or a file it includes) reads; without `-P`, each `-DNAME=` MUST be read by some CMake file of the
  project or named in `CMakePresets.json` (`OPTION`).
- **FR-005**: The check MUST read files only, start no process and never build.
- **FR-006**: The test `docs.build_guide_commands_exist` MUST pass only with 0 defects; its summary names the blocks,
  commands and names checked.
- **FR-007**: The self-test MUST plant `PRESET` (unknown preset), `TARGET`, `SCRIPT`, `OPTION` and `HOST`, see each
  reported, and keep a clean planted tree clean.
- **FR-008**: The build guide's blocks get their host tags (Windows blocks `host=windows`, the Linux block `host=linux`);
  no other page or new docs file changes.

### Key Entities

- **Build block**: a fenced block of the build guide with at least one build command line.
- **Named thing**: a preset (with kind), target, script file or option variable named by a command.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of build blocks in the guide carry a host tag and 100% of named presets, targets, scripts and options
  exist (0 defects).
- **SC-002**: Each of the five planted defect classes, including an unknown preset, is detected in the self-test.
- **SC-003**: The check finishes in under 10 seconds and starts no process.

## Assumptions

- `CMakePresets.json` holds every preset (the repository has no committed user presets file).
- "Reads a variable" means the variable name appears in the script or CMake file as `${NAME}`, `DEFINED NAME` or a bare
  word in an `if()`; a name that appears nowhere is not read.
