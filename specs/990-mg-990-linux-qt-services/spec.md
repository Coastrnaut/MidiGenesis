# Feature Specification: Sandbox, project lock, MIDI devices and the FluidSynth and projectM loaders on Linux (MG-990)

**Feature Branch**: `feat/mg-989-991-linux-qt-hosts` (group L3, Round 7)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-990 — Sandbox, project lock, MIDI devices and the FluidSynth and projectM loaders on
Linux. Ports src/qt sandbox, midi_devices, fluidsynth_loader and projectm_library and src/workspace_qt/project_lock
onto the seam (no automatic download)."

Authority: docs/lab/engineering/rounds/round7/round7-plan.md, group L3, MG-990 (predecessor MG-989) and the plan's
common conditions (platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only;
the run of record stays on Windows).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One writer per workspace on Linux (Priority: P1)

A person on Linux opens a song workspace in the studio and, by mistake, opens it again in a second studio or in the
workspace CLI. The second session opens it read-only and names the holder (process, app, version, start time), exactly
as on Windows. When the first session ends (even by a crash) the lock is gone and the next session becomes the writer
and is told whether the previous session closed normally.

**Why this priority**: two writers on one SQLite workspace would corrupt the person's music.

**Independent Test**: `qt.r7_linux_services` acquires the lock in a temporary workspace, then a second acquire in the
same process (a separate open of the lock file) and a probe report "held by another"; after release a new acquire
succeeds and reports a normal close; a holder that never released is reported as crashed.

**Acceptance Scenarios**:

1. **Given** a workspace whose lock is held, **When** a second session tries to acquire it, **Then** it gets
   "held by another" with the holder described and no lock.
2. **Given** a held lock, **When** the read-only probe runs, **Then** it reports `held` without creating, truncating or
   writing the lock file.
3. **Given** a released lock, **When** a new session acquires it, **Then** it succeeds and reports that the previous
   session closed normally; **Given** a description left in the "held" state with no live holder, **Then** the new
   session reports the previous session ended without closing.

### User Story 2 - Optional audio libraries report problems instead of crashing (Priority: P1)

A person on Linux points the studio at a FluidSynth or libprojectM library that is missing, is not a library, or is a
library for another platform. The studio reports a clear typed error and keeps running; it never downloads anything.
A real installed library loads and works as on Windows.

**Why this priority**: a crash or hang on a wrong path is the most common failure when people configure optional
libraries.

**Independent Test**: `qt.r7_linux_services` points both loaders at a missing path, a relative path, a text file and a
library image for the other platform; each returns the expected error code; the library-image check is exercised on
every platform with hand-built headers.

**Acceptance Scenarios**:

1. **Given** a path that does not exist, **When** FluidSynth is loaded, **Then** the error is `fluidsynth.library_missing`;
   for projectM `projectm.not_found`.
2. **Given** a relative path, **Then** the errors are `fluidsynth.library_missing` and `projectm.path_not_absolute`.
3. **Given** a file with a library name whose content is not a library for this platform (text, or a Windows DLL on
   Linux, or a Linux library on Windows), **Then** the errors are `fluidsynth.load_failed` and
   `projectm.not_a_library`, and no system dialog appears.
4. **Given** Windows, **Then** every message and code of both loaders is unchanged.

### User Story 3 - Sandbox and MIDI devices are honest on Linux (Priority: P2)

On Linux the studio does not pretend to isolate extension workers or to have native MIDI ports: the sandbox refuses to
run a worker (`sandbox.unavailable`) and the native MIDI ports list no devices and refuse to open with
`midi.device_missing`; the mock MIDI ports used by tests and the offline path work everywhere.

**Why this priority**: refusing is the safe default; a Linux sandbox (namespaces) and ALSA MIDI are separate work.

**Independent Test**: `qt.r7_linux_services` on Linux checks the sandbox refusal and the empty native port lists; on
Windows it checks that the native port API name is unchanged (`winmm`) and the sandbox availability call answers.

**Acceptance Scenarios**:

1. **Given** Linux, **When** a sandboxed run is requested, **Then** it is refused with `sandbox.unavailable` and nothing runs.
2. **Given** Linux, **When** native MIDI devices are listed, **Then** the list is empty and opening port 0 fails with
   `midi.device_missing`.

### Edge Cases

- A lock description larger than 4096 bytes or unparseable: reported as unreadable, never trusted.
- The workspace directory does not exist: `ws.lock.dir` on both platforms.
- The lock file cannot be opened (permissions): `ws.lock.io` with the operating-system error text.
- A versioned Linux library name (`libfluidsynth.so.3`) is accepted as a library name.
- A library image for a 32-bit or non-x86-64 machine is refused as not a library for this platform.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project lock MUST work on Linux with the same contract as on Windows: one writer per workspace decided
  only by an operating-system lock on one byte of `<dir>/workspace.lock` far beyond the description, released by the
  operating system when the holder ends; holder description in `mg.workspace.lock/1` JSON; no host, user or path in it.
- **FR-002**: The Linux lock MUST conflict between two opens of the lock file in the same process (so the studio and an
  in-process CLI, or two tests, see each other), not only between processes.
- **FR-003**: The read-only probe MUST NOT create, truncate or write the lock file on Linux.
- **FR-004**: Diagnosis messages (held by another, crashed previous session, normal close, unreadable description) MUST
  be the same text on both platforms; Windows messages and error codes stay byte-identical.
- **FR-005**: The FluidSynth and projectM loaders MUST load on Linux from an absolute path to a regular file with a
  Linux shared-library name (`.so` or `.so.<version>`) whose image is a 64-bit x86-64 ELF shared library; anything else
  is refused with the existing typed codes before the system loader sees the file.
- **FR-006**: Loader failures MUST be typed errors; no crash, no system dialog, no search of the current directory or
  PATH for the library itself, and nothing downloaded.
- **FR-007**: The Windows loaders' checks, codes and messages MUST stay byte-identical.
- **FR-008**: On Linux the sandbox MUST refuse with `sandbox.unavailable`; native MIDI ports MUST list no devices and
  refuse to open with `midi.device_missing`.
- **FR-009**: The test `qt.r7_linux_services` MUST cover FR-001..FR-008 on Windows and Linux (platform-specific cases
  skipped with a named reason on the other platform).
- **FR-010**: mg_core MUST stay Qt-free; the changes stay in the Qt service and workspace adapter layers.

### Key Entities

- **Project lock**: lock file `<dir>/workspace.lock`, lock byte at offset 2^40, holder description.
- **Native library image**: the header facts that make a file a library for this platform (Windows: PE with an AMD64
  machine; Linux: ELF64, little-endian, x86-64, shared object).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the existing Windows project-lock, FluidSynth, projectM, sandbox and MIDI device tests pass
  unchanged.
- **SC-002**: A second writer is refused in 100% of attempts while the first holds the lock (both platforms).
- **SC-003**: 0 crashes or dialogs across the planted wrong-library cases; each yields its typed code.
- **SC-004**: The probe leaves the lock file's bytes and modification time unchanged in 100% of runs.

## Clarifications

### Session 2026-12-07

Resolved by the group agent with documented, reversible defaults (autonomous run rule; no question asked):

- Q: Should the Linux worker sandbox be built now (namespaces plus resource limits) or keep refusing? → A: Keep
  refusing with `sandbox.unavailable` (FR-008). Running an untrusted worker without proven network isolation would break
  the offline rule; a Linux sandbox is a follow-up with its own fault tests.
- Q: Which Linux lock primitive gives one writer when two opens happen in the same process? → A: Open-file-description
  locks on the lock byte (they belong to each open of the file, unlike per-process record locks), released by the
  kernel when the file closes or the process ends (FR-002).
- Q: Which Linux library names are accepted? → A: `*.so` and `*.so.<digits>[.<digits>...]` (FR-005, Edge Cases); the
  dynamic loader resolves the library's own dependencies by its normal rules, the library itself only by the absolute
  path given.
- Q: Does a Windows DLL on Linux (or a Linux library on Windows) count as missing or as not loadable? → A: Not loadable:
  `fluidsynth.load_failed` / `projectm.not_a_library` (User Story 2 scenario 3); a missing file stays
  `fluidsynth.library_missing` / `projectm.not_found`.
- Q: Should Linux get native MIDI ports (ALSA) here? → A: No; native ports list nothing and refuse (`midi.device_missing`),
  as the existing non-Windows ports already do; ALSA support is a follow-up (FR-008).

## Assumptions

- No Linux compiler exists on the agent machine (WSL images have none, rechecked 2026-12-07): the Linux branches are
  written against POSIX and compiled by the L4 Linux CI; the portable parts (library-image checks, shared diagnosis
  text) are tested on Windows now.
- A Linux worker sandbox (user and network namespaces with resource limits) and ALSA sequencer MIDI ports are separate
  follow-ups reported to the lead; this feature keeps the safe refusals.
- The MG-986 platform header is not needed by these layers (they use Qt and the operating system directly in the
  per-platform branches).
