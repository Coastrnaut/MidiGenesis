# Feature Specification: tools/repo_check and the CMake scripts on the platform seam

**Feature Branch**: `feat/mg-986-988-linux-seams` (group L2; spec directory `specs/988-mg-988-repo-check-portable`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-988 (Round 7 group L2): Moves the repo_check checks (offline_probe_os, performance_gate, perf_report, release_readiness, screenshot_inventory, tooling_portable, ux_json) onto the seam; the offline probe reads /proc/net on Linux. Also cmake/build_token.cmake, msvc_env.cmake (a no-op on Linux), agent_slot.cmake and gate.cmake run on Linux with Linux presets. Determinism criteria (lead decision 2026-12-06). Platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; the run of record stays on Windows. Acceptance: the governance checks give the same verdicts on Windows; the offline probe self-test passes on Linux; Windows behaviour unchanged (existing script tests); the scripts run their self-tests on Linux; `ctest -R \"^(governance\.r7_repo_check_portable|governance\.r7_cmake_scripts_portable)$\"` passes."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, section "L2". Predecessor MG-986 (seam, same branch).

Ordering constraint (lead brief 2026-12-07): `cmake/build_token.cmake` is edited by chore C23 (slot-4); its Linux
part starts only after C23 is on main and merged into this branch.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: What changes in tooling_portable, which has no platform branch of its own? → A: Only its allowlist: the offline-probe entry names the new Windows layer file (`offline_probe_os_windows.cpp`) instead of `offline_probe_os.cpp`, the CMake import-library entry stays, and the POSIX layer gets one permanent `shell-launch` entry (it starts the observed program with fork/execve, the POSIX counterpart of the Windows layer's process start; implement-time correction: the guard's shell-launch rule covers fork and exec); its self-tests stay unchanged.
- Q: How does the offline-probe split keep the Windows behaviour identical? → A: `offline_probe_os.cpp` is renamed to `offline_probe_os_windows.cpp` with its `#if defined(_WIN32)` wrapper removed and its body unchanged; the stub branch becomes `offline_probe_os_posix.cpp` with the /proc implementation; tools/repo_check/CMakeLists.txt removes the glob match of both and adds exactly one by host.
- Q: How is the POSIX host simulated for the script test on Windows? → A: A test-only cache variable `MG_SIMULATE_HOST` (`posix` or `windows`) read by a new shared include `cmake/host_platform.cmake`; unset means the real host. Only `governance.r7_cmake_scripts_portable` sets it.
- Q: Does the gate manifest change on Linux? → A: No key changes: the manifest keeps its keys and order (including the historical `powershell` key); only the recorded step commands name the Linux presets.
- Q: Are Linux results claimed? → A: No. Linux compile and self-tests are not run on this host (no toolchain in WSL); they are recorded as not run and left to the first Linux build.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The repository checks give the same verdicts and build on Linux (Priority: P1)

The governance checks hosted by `mg_repo_check` carry `_WIN32` branches that encode Python-on-Windows behaviour
(CRLF text writes, case-insensitive file-name matching and ordering, the exception name for opening a folder, the
offscreen plugin's file-name case). They move onto the seam traits, so the same source builds on Linux with the POSIX
answers, and every Windows verdict stays identical.

**Why this priority**: these checks gate every merge; a Windows verdict change would block the batch gates.

**Independent Test**: the existing `governance.*` CTests of the moved checks pass unchanged on Windows, and
`governance.r7_repo_check_portable` finds no `_WIN32` outside the one allowlisted OS layer of the moved checks
(planted self-test).

**Acceptance Scenarios**:

1. **Given** the Windows build after the change, **When** the existing CTests of performance_gate, perf_report,
   release_readiness, screenshot_inventory, tooling_portable, ux_json and offline_probe run, **Then** each gives the
   same verdict and output as before.
2. **Given** the moved check sources, **When** `governance.r7_repo_check_portable` scans them, **Then** no `_WIN32`
   remains outside the platform implementation files of the offline probe, and a planted `_WIN32` line is detected.

---

### User Story 2 - The offline probe observes connections on Linux (Priority: P1)

`mg_repo_check offline-probe` proves that a program opens no outbound connection. On Windows it reads the IP Helper
tables; off Windows it has reported "observer unavailable". On Linux it now reads `/proc/net/tcp`, `tcp6`, `udp` and
`udp6`, maps socket inodes to processes through `/proc/<pid>/fd`, follows the process tree through
`/proc/<pid>/stat`, and starts the observed program with its own pipes, so its self-test passes on Linux.

**Why this priority**: the offline rule (constitution II) must be provable on the second platform.

**Independent Test**: on Linux, `mg_repo_check offline-probe --self-test` passes (dev fixtures; recorded as not run on
a host without a Linux toolchain, never as a pass). On Windows the existing offline-probe tests are unchanged.

**Acceptance Scenarios**:

1. **Given** a Linux build, **When** the offline probe self-test runs, **Then** the seeded loopback connection is
   observed for the child's process tree and the proxy sink counts its attempts.
2. **Given** a host where `/proc/net` cannot be read, **When** the probe runs, **Then** it reports the observer
   unavailable (exit 2), as before.

---

### User Story 3 - The agent and gate scripts run on Linux with Linux presets (Priority: P2)

`cmake/msvc_env.cmake` becomes a pass-through on a non-Windows host (runs the command directly with its exit code);
`cmake/agent_slot.cmake` and `cmake/gate.cmake` choose the Linux presets on a Linux host (configure preset family
`linux-gcc`, overridable); executable names drop `.exe` off Windows; Windows-only steps (job runner, cpack zip) are
skipped off Windows with a stated reason. `cmake/build_token.cmake` gets the same host rule after chore C23.

**Why this priority**: Linux CI and Track B need the same scripts; Windows must not change.

**Independent Test**: `governance.r7_cmake_scripts_portable` runs on Windows with a simulated POSIX host
(`MG_SIMULATE_HOST=posix`, test-only input) and checks: msvc_env runs a command directly with its exit code; the gate's
`commands` listing names the `linux-gcc` presets; agent_slot resolves `linux-gcc` as its default preset and
`mg_ledger` without `.exe`. Without the simulation the Windows outputs equal today's (the existing script tests).

**Acceptance Scenarios**:

1. **Given** a simulated POSIX host, **When** msvc_env wraps `cmake -E true` and a failing command, **Then** the exit
   codes pass through and vcvars is never looked up.
2. **Given** a simulated POSIX host, **When** `gate.cmake -DGATE_ACTION=commands` runs, **Then** every preset in the
   listing starts with `linux-gcc`; on the real Windows host it prints today's `windows-msvc` commands.
3. **Given** the existing tests `governance.build_token`, `governance.job_run`, `governance.r6_agent_slot_*`,
   `governance.r6_gate_*` and `governance.msvc_flags_guard`, **When** they run on Windows, **Then** they pass unchanged.

### Edge Cases

- `MG_SIMULATE_HOST` set to anything other than `posix` or `windows` is refused with a clear message; it is a test
  input only and never changes a real Windows run (unset by default).
- A Linux host with a preset family that does not exist yet (MG-983 not merged): configure fails at the preset with
  CMake's own message; nothing else changes.
- Case-only differences of file names keep their Windows order on Windows and byte order on POSIX.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: performance_gate, perf_report, release_readiness, screenshot_inventory and ux_json (and offline_probe's
  plugin-name rule) MUST take their platform answers from the seam traits (`kWindows`, `kTextNewline`,
  `kCaseInsensitiveFileNames`); no `_WIN32` remains in them.
- **FR-002**: The offline probe's OS layer MUST be split into a Windows file (today's code, unchanged behaviour) and a
  POSIX file chosen by CMake, the POSIX file implementing observer rows from `/proc/net/{tcp,tcp6,udp,udp6}`, process
  descendants from `/proc/<pid>/stat`, child start with captured output and environment, the loopback proxy sink, the
  seeded self-test child and `selfPath` from `/proc/self/exe`; any unreadable `/proc` table reports the observer
  unavailable.
- **FR-003**: tooling_portable's allowlist MUST name the new offline-probe files exactly (no stale entry), and its
  own self-tests stay green.
- **FR-004**: msvc_env.cmake MUST run the command unchanged off Windows; agent_slot.cmake and gate.cmake MUST choose
  the preset family by host (Windows `windows-msvc`, POSIX `linux-gcc`, overridable with `GATE_PRESET_FAMILY` /
  `CONFIGURE_PRESET`) and executable suffixes by host; Windows command text, manifests and logs unchanged.
- **FR-005**: build_token.cmake MUST get the host rule only after chore C23 is merged; until then it is not edited.
- **FR-006**: CTest `governance.r7_repo_check_portable` MUST scan the moved checks for `_WIN32` (allowed only in the
  offline probe's platform files) with a planted self-test; CTest `governance.r7_cmake_scripts_portable` MUST cover
  US3's scenarios with the simulated host.
- **FR-007**: No script or check may download, contact the network or install anything; Linux runs use dev fixtures.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 `_WIN32` in performance_gate.cpp, perf_report.h, release_readiness.cpp, screenshot_inventory.cpp, ux_json.cpp and offline_probe.cpp (was 8 lines: 1, 1, 2, 2, 1, 1).
- **SC-002**: every existing governance/repo_check test of the moved checks and scripts passes unchanged on Windows.
- **SC-003**: `ctest -R "^(governance\.r7_repo_check_portable|governance\.r7_cmake_scripts_portable)$"` passes.
- **SC-004**: Linux: offline probe self-test and script self-tests pass, or are reported "not run: no Linux toolchain".
- **SC-005**: build_token.cmake on the host rule with its 16 cases green, or reported open because C23 had not landed.

## Assumptions

- Linux preset names follow MG-983's plan (`linux-gcc`, `linux-clang`); the gate derives build and test presets as
  `<family>-release`, `<family>-debug`, `<family>-core`, `<family>-core-release` (divergence note for MG-983).
- The offline probe POSIX layer cannot be compiled on this host (no Linux toolchain in WSL, checked 2026-12-07); it is
  written against POSIX/Linux interfaces and its compile and self-test are left to the first Linux build (MG-993 CI).
