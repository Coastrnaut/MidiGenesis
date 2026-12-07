# Feature Specification: Studio hosts, CLI entry points and the studio window (offscreen) on Linux (MG-991)

**Feature Branch**: `feat/mg-989-991-linux-qt-hosts` (group L3, Round 7)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-991 — Studio hosts, CLI entry points and the studio window (offscreen) on Linux.
src/cli, src/cli_ws and src/mcp entry points (main, studio host, MCP main, bench, script) on the seam, with SetErrorMode
kept on Windows. Also src/gui (main window, piano roll acceleration, system prefs) on the seam; Linux runs with
QT_QPA_PLATFORM=offscreen in tests."

Authority: docs/lab/engineering/rounds/round7/round7-plan.md, group L3, MG-991 (predecessors MG-986, MG-990), risk R7
("pinned Windows dev-fixture hashes in each L feature") and the plan's common conditions (determinism criteria; Windows
dev outputs byte-identical; Linux CI on dev fixtures only; the run of record stays on Windows).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Windows command-line output does not change (Priority: P1)

A researcher or script on Windows runs the studio hosts (`midigenesis_studio_core`, `midigenesis_ws`), the MCP servers
and the MGL command line exactly as before. Every byte they print for the pinned dev fixtures is the same as before the
Linux work.

**Why this priority**: the Windows record and every Round 6 evidence chain depend on identical outputs.

**Independent Test**: `cli.r7_linux_hosts` runs a fixed list of commands on dev fixtures and compares the SHA-256 of
each standard output with a pinned Windows value committed beside the test.

**Acceptance Scenarios**:

1. **Given** the pinned list, **When** `cli.r7_linux_hosts` runs on Windows, **Then** every output hash equals its pinned
   Windows value.
2. **Given** a planted one-byte change in a pinned value, **When** the comparison runs, **Then** the test names the
   command whose hash differs (the comparison is not vacuous).

### User Story 2 - The same catalog on both platforms (Priority: P1)

A person on Linux asks `midigenesis_studio_core studio --help --json` for the command catalog and gets byte-for-byte the
same JSON as on Windows (no platform paths, suffixes or line-ending differences in it).

**Why this priority**: the catalog drives the generated clients and the experiment scripts on both platforms.

**Independent Test**: `cli.r7_linux_hosts` checks on every platform that both hosts' catalogs carry no
platform-dependent bytes (no carriage return, no `.exe`, no drive-letter or POSIX absolute path) and writes the catalog
bytes and their SHA-256 to the test's work folder, so the Linux CI can compare them with the Windows bytes of the same
commit. The catalog is not hash-pinned: it changes with every new studio command, and a determinism pin may never
change in place.

**Acceptance Scenarios**:

1. **Given** Windows or Linux, **When** `studio --help --json` runs, **Then** its output has no platform-dependent bytes,
   so the same commit gives the same catalog on both platforms.

### User Story 3 - The entry points work on Linux (Priority: P1)

On Linux the hosts read their arguments, environment and executable path through the platform seam: the MCP server's
`--print-config` names the real executable, the script runner records the binary's own hash, the bench reports the
machine (processor, logical processors, memory, operating system) and peak memory, and the studio key ring reports that
no secure key store is available (until a Linux key ring exists) instead of failing obscurely.

**Why this priority**: without it the Linux binaries build but report empty or wrong host facts.

**Independent Test**: `cli.r7_linux_hosts` on Linux checks that the MCP print-config executable path exists, that the
bench host block has a non-"unknown" operating system and processor count, and that `studio keys list` refuses with
`studio.host.no_key_store`; on Windows those cases are skipped with the reason "Linux only" (Windows behaviour is
covered by the pinned hashes and existing tests).

**Acceptance Scenarios**:

1. **Given** Linux, **When** the MCP server prints its configuration, **Then** the executable path is absolute and exists.
2. **Given** Linux, **When** the bench runs, **Then** the host block reports the operating system name and the logical
   processor count; peak memory is a positive number.
3. **Given** Linux, **When** a key-ring command runs, **Then** it refuses with `studio.host.no_key_store`.

### User Story 4 - The studio window opens offscreen (Priority: P2)

On Linux CI (no display) the studio main window is created, shown and closed with the offscreen platform, in both the
classic and the Studio 2.0 shell, without touching the person's settings, audio devices, MIDI devices or keyring.

**Why this priority**: it proves the GUI layer builds and starts on Linux; real interactive use is out of scope for CI.

**Independent Test**: `gui.r7_linux_offscreen` creates both shells with isolated settings, mock MIDI ports, no audio
device and an in-memory credential store, shows them, processes events and closes them; it asserts the offscreen
platform is active, the piano roll rendering probe answers, and the system-preference readings fall back to neutral
values off Windows.

**Acceptance Scenarios**:

1. **Given** the offscreen platform, **When** each shell is created and shown, **Then** the window is visible, has a title
   and closes cleanly.
2. **Given** a non-Windows platform, **When** the text scale and animation settings are read, **Then** they are 100 % and
   on (neutral); on Windows the existing readings are unchanged.

### Edge Cases

- An executable path that cannot be resolved (no /proc): the MCP server falls back to the absolute argv[0] path (as on
  Windows when GetModuleFileNameW fails).
- A host fact that cannot be read on Linux is reported as "unknown" or 0, never as a guess.
- Windows console code-page and binary-mode handling of standard streams stay exactly as they are.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Windows outputs of the hosts, MCP servers and MGL command line MUST stay byte-identical on the pinned dev
  fixtures; the pins are committed with the test and checked on every Windows run.
- **FR-002**: `midigenesis_studio_core studio --help --json` MUST produce the same bytes on Windows and Linux for the same
  commit: the catalogs of both hosts MUST carry no platform-dependent bytes (checked on every platform; not hash-pinned,
  see Clarifications).
- **FR-003**: On Linux the hosts MUST obtain environment values through the platform seam (MG-986) instead of
  per-file platform code where the seam offers the operation.
- **FR-004**: On Linux the MCP server's executable path, the script runner's binary hash and the bench host facts and
  peak memory MUST come from the operating system (proc file system, system configuration, uname, resource usage);
  unreadable facts are "unknown" or 0.
- **FR-005**: Windows error-dialog behaviour MUST be kept: entry points that set the Windows error mode keep doing so
  (through the seam where they use it); no entry point gains or loses dialog suppression in this feature.
- **FR-006**: The studio key ring on Linux MUST refuse with `studio.host.no_key_store` (no plain-text fallback).
- **FR-007**: The studio window MUST start and close with the offscreen platform in tests on Linux and Windows, in both
  shells, with isolated settings and mock devices.
- **FR-008**: GUI system-preference readings and the piano-roll remote-session check MUST keep their Windows behaviour
  and return neutral values elsewhere.
- **FR-009**: The tests `cli.r7_linux_hosts` and `gui.r7_linux_offscreen` MUST cover FR-001..FR-008 (Linux-only cases
  skipped with a named reason on Windows); a planted pin change MUST fail the hash comparison.
- **FR-010**: Determinism criteria of the plan hold: no new floating-point output path; mg_core stays Qt-free.

### Key Entities

- **Pinned output**: command line, fixture, SHA-256 of standard output on Windows (tests/r7/linux_qt/host-pins.txt).
- **Host block**: processor, logical processors, memory bytes, operating system (bench environment section).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of pinned Windows outputs match their hashes.
- **SC-002**: The catalog output has zero platform-dependent bytes on Windows and Linux (same commit, same bytes).
- **SC-003**: 100% of existing Windows GUI and CLI tests pass unchanged.
- **SC-004**: The offscreen smoke test opens and closes both shells in under 60 seconds.

## Clarifications

### Session 2026-12-07

Resolved by the group agent with documented, reversible defaults (autonomous run rule; no question asked):

- Q: Which commands are pinned for Windows byte-identity? → A: Commands whose output depends only on the binary and
  committed dev fixtures (no clock, host, path or version string): the MGL grammar in JSON and EBNF from
  `midigenesis`, and `midigenesis` MGL validation of the committed dev fixture tests/fixtures/r6/main/songs/main-01.mgl.
  Lead decision (2026-12-07, after the main merge moved both catalogs with the MG-898..902 stats commands): the studio
  catalogs are not hash-pinned (determinism pins never change in place, and the catalog grows with every command); they
  are checked for platform-dependent bytes instead (FR-002). Reversible: a catalog pin can be added once the command set
  is frozen (MG-769). Pins live in tests/r7/linux_qt/host-pins.txt (FR-001).
- Q: "SetErrorMode kept on Windows": should the hosts start suppressing dialogs? → A: No behaviour change. No studio host
  entry point sets the Windows error mode today (only mg_job_run, owned by L2), so nothing is added or removed; a later
  feature may add it through the seam (FR-005).
- Q: How is the executable path found on Linux? → A: readlink of /proc/self/exe; on failure the absolute argv[0] path,
  as the Windows fallback (Edge Cases).
- Q: Where is the GUI smoke test registered? → A: In the studio test runner (Widgets), as `gui.r7_linux_offscreen`, with
  QT_QPA_PLATFORM=offscreen and the neutral system-preference mode (FR-007).
- Q: What does the bench report as peak memory on Linux? → A: The peak resident set size from the process resource usage
  (kilobytes times 1024), the closest equivalent to the Windows peak working set (FR-004).

## Assumptions

- MG-986 (the platform seam) lands from group L2; the parts that need it (environment through the seam) are implemented
  after it is on main; everything else is implemented and tested on Windows first.
- No Linux compiler on the agent machine (rechecked 2026-12-07): Linux branches are compiled and the Linux-only cases run
  on the L4 Linux CI.
- A Linux key ring for `midigenesis_ws studio keys` is a follow-up (that host may not link the Qt service layer, MG-332).
