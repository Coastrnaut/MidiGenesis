# Feature Specification: README and guide commands tagged with their host and run offline (MG-1856)

**Feature Branch**: `feat/g-docs-2` (group branch; spec folder `specs/1856-mg-1856-user-documentation-operator-guard-part-2`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1856 (user documentation, operator: guard, part 2: README and guide commands; source
CAP-0341), narrowed 2026-12-20 under owner decision 322. AC-2: Each product-tool console command shown in the README and
the guides is tagged with its host (Windows, Linux or macOS) and runs offline on that host with the documented exit code.
Test docs.documented_commands_run [fail: A documented command fails or needs the network on its named host.] The build
guide's cmake and ctest commands belong to MG-3784."

**Background**: an operator copies commands from the README and the guides. Most command examples are already run by the
documentation check, but nothing says which computer (Windows, Linux or macOS) a command is meant for, and several
command examples are written as plain text that nothing runs. One of them is wrong today: the professional guide shows
`midigenesis studio export ...`, which the `midigenesis` program refuses (exit 2); the studio commands belong to
`midigenesis_ws`. Other plain-text examples (`midigenesis aliases --resolve`, `score-check`, the `lanes` commands, the
song-marks exports) show output that no check compares with the program.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: Which hosts do the existing examples name? → A: All three (`host=windows,linux,macos`): the command-line tools are
  the same portable programs on every platform and the documentation tests already run these examples on each CI host; a
  block that only works on one platform names only that platform.
- Q: Does the host filter also apply to `docs.check`, which runs the examples of every public page? → A: Yes, the same
  `--host` value is passed to it; a block with no host tag outside the five pages keeps running on every host as today
  (the tag is required only in the five pages).
- Q: Is the studio window program (`midigenesis_studio`) a console command to run? → A: No. It opens a window and has no
  offline exit code to compare; it stays out of scope with the test harness programs and the build commands.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every documented command says where it runs and is run (Priority: P1)

An operator reads a command example in the README or one of the four guides (quickstart, engines, AI composer,
professional). The example names the computers it is for, and the documentation check has run it on that kind of
computer, offline, and seen the documented output and exit code.

**Why this priority**: it is the acceptance: a command a person copies must work where the page says it works.

**Independent Test**: run `docs.documented_commands_run`; it lists how many command blocks and commands it ran on this
host and passes with 0 defects.

**Acceptance Scenarios**:

1. **Given** the five pages, **When** the check runs, **Then** every block holding a product-tool command line is either
   a run example tagged with its hosts or a marked usage synopsis, and every run example for this host runs with the
   documented output and exit code.
2. **Given** a run example whose host list does not include this host, **When** the check runs on this host, **Then** the
   block is counted as for another host and not run.
3. **Given** the professional guide's export example, **When** the check runs, **Then** it uses the studio command of
   `midigenesis_ws` and passes.

### User Story 2 - A wrong, untagged or online command is refused (Priority: P1)

A maintainer adds or changes a command example. The check fails when the command fails or exits with another code than
documented, when the block has no host tag or an unknown host, when a product-tool command sits in an untagged block, or
when the command needs the network.

**Why this priority**: the ledger's failing case: a documented command that fails or needs the network on its named host.

**Independent Test**: the docs check's self-test plants each defect in a small documentation tree and sees it reported.

**Acceptance Scenarios**:

1. **Given** a run example with a wrong exit code or wrong output, **When** the check runs, **Then** it reports `EXIT` or
   `DRIFT` (as today).
2. **Given** a run example without `host=` or with an unknown host name, **When** the check runs, **Then** it reports
   `HOST`.
3. **Given** a product-tool command line in a block that is neither a run example nor a usage synopsis, **When** the check
   runs, **Then** it reports `UNVERIFIED`.
4. **Given** a run example naming a network option (an endpoint or URL, a key file, or a provider other than offline,
   mock or replay), **When** the check runs, **Then** it reports `NETWORK` and does not run the command.

### Edge Cases

- A usage synopsis (an option list with placeholders) is not a runnable command; it is marked as one and must hold no
  `$ ` command lines.
- The studio window program and the test harness programs (`mg_qt_tests` real runs) are not product console tools and are
  out of scope; the build commands (cmake, ctest) belong to MG-3784.
- Commands named inline in a sentence (in backticks) are not command examples; this feature covers fenced command blocks.
- A run example tagged for all three hosts runs on each CI host where the documentation tests run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In README.md and docs/guides/quickstart.md, engines.md, ai-composer.md and professional.md, every fenced
  block containing a command line of `midigenesis`, `midigenesis_ws` or `midigenesis_mcp` MUST be tagged either as a run
  example (`mg-verify`) with a host tag `host=` listing one or more of `windows`, `linux`, `macos`, or as a usage
  synopsis (`mg-usage`).
- **FR-002**: Run examples MUST run on the current host only when it is in their host list, in a fresh scratch folder,
  with no shell, and MUST match the documented output lines and exit code (existing examples rules).
- **FR-003**: The check MUST refuse (`NETWORK`) a run example whose command names `--endpoint`, `--key-file`, an
  `http://` or `https://` address, or `--provider` with a value other than `offline`, `mock...` or `replay...`, without
  running it.
- **FR-004**: The check MUST report `HOST` (missing or unknown host), `UNVERIFIED` (product command in an untagged block)
  and `USAGE` (a `$ ` line inside a usage synopsis).
- **FR-005**: The test `docs.documented_commands_run` MUST run the host-tag rules and the run examples of the five pages
  only, on the host the build is for, and pass only with 0 defects; its summary names the host, the blocks and commands
  run and the blocks for other hosts.
- **FR-006**: The plain-text command examples of the five pages MUST become run examples (with any set-up commands they
  need, such as generating the song first) or usage synopses; the professional guide's `midigenesis studio export` MUST
  become `midigenesis_ws studio export`.
- **FR-007**: The docs check's self-test MUST plant `HOST`, `UNVERIFIED`, `NETWORK` and `USAGE` and see each reported,
  while the clean planted tree stays clean.
- **FR-008**: The pages stay plain English; no new documentation file is added.

### Key Entities

- **Command block**: a fenced block in one of the five pages with at least one product-tool command line.
- **Run example**: a command block tagged `mg-verify` with `host=` and `$ ` command lines, expected output and `[exit N]`.
- **Usage synopsis**: a command block tagged `mg-usage` listing a command's options, never run.
- **Host**: `windows`, `linux` or `macos`; the build's host is passed to the check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of command blocks in the five pages are run examples with a host tag or marked usage synopses
  (0 `UNVERIFIED`, 0 `HOST` defects).
- **SC-002**: Every run example for the Windows host runs offline with the documented exit code and output on Windows
  (0 `EXIT`, `DRIFT` or `NETWORK` defects in `docs.documented_commands_run`).
- **SC-003**: Each of the four planted defect classes is detected in the self-test.

## Assumptions

- The product console tools work offline by default; a command only reaches the network with the options FR-003 names.
- The existing `docs.check` keeps running every run example of all public pages; the new test is the focused
  acceptance run of the five pages and adds the host-tag rules.
- Linux and macOS runs of the documentation tests follow the same tags; the CI host decides which blocks run.
