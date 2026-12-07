# Feature Specification: Linux configure, build and test presets (GCC and Clang, Ninja, Qt 6 for Linux)

**Feature Branch**: `feat/mg-983-985-linux-build` (group L1; spec directory `specs/983-mg-983-linux-presets`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-983 (Round 7 L1): Adds linux-gcc and linux-clang configure, build and test presets
(Ninja, Release and Debug, Qt 6 prefix from an environment variable, no download), portable compiler flags in cmake/
(-ffp-contract=off for GCC and Clang; no -ffast-math, no -march=native, checked by a governance test), and the mg_core
Qt-free link check on Linux. No MinGW. Acceptance: the Windows presets and their outputs are unchanged (preset JSON
diff limited to added entries); on Linux `cmake --preset linux-gcc` configures and builds mg_core;
`governance.qt_free_core` passes on both; `governance.r7_fp_flags` fails on a planted -ffast-math, -march=native or
missing -ffp-contract=off; `ctest --preset windows-msvc-release -R
\"^(governance\.r7_linux_presets|governance\.qt_free_core|governance\.r7_fp_flags)$\"` passes."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, group L1 and the determinism criteria of
section 3 (c). Predecessor MG-869 (passed). Group L2 (MG-986..988, on main) already names the Linux preset family
`linux-gcc` in `cmake/host_platform.cmake`, `cmake/gate.cmake` and `cmake/agent_slot.cmake`; this feature supplies
exactly the presets those scripts call.

**Verification limit (stated plainly)**: this host has no GCC, Clang or CMake on Linux (WSL Ubuntu has none) and
nothing may be installed. A Linux configure, a Linux build of mg_core, `governance.qt_free_core` on Linux and the
GCC/Clang warning state are therefore **unverified** by this feature. They are first exercised by the Linux CI job
(MG-993, group L4). This feature never claims them; it verifies the preset file and the flag rules on Windows.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A developer on Linux configures, builds and tests with named presets (Priority: P1)

A developer or the Linux CI job on a Linux x64 host runs `cmake --preset linux-gcc` (or `linux-clang`), then
`cmake --build --preset linux-gcc-release` and `ctest --preset linux-gcc-release`, the same way Windows uses the
`windows-msvc` family. The core-only variants (`linux-gcc-core`, `linux-clang-core`) build without Qt. Qt 6 for Linux
is found from what the developer already has (an explicit prefix, the `QTDIR` or `MIDIGENESIS_QT_DIR` environment
variable, or the system Qt); nothing is downloaded.

**Why this priority**: the Linux platform (owner amendment 2026-12-06) has no entry point without these presets, and
the L2 gate, slot and token scripts already call these names.

**Independent Test**: `governance.r7_linux_presets` reads the preset file and confirms every required Linux preset
exists with the right generator, host condition, compilers, configurations and links between presets; planted broken
preset files are refused.

**Acceptance Scenarios**:

1. **Given** the preset file, **When** `governance.r7_linux_presets` runs, **Then** the configure presets
   `linux-gcc`, `linux-gcc-core`, `linux-clang`, `linux-clang-core`, the build presets `<family>-debug`,
   `-release`, `-core-debug`, `-core-release`, `-install` and the test presets `<family>-debug`, `-release`,
   `-core-debug`, `-core-release` exist for both families and the test reports OK.
2. **Given** a planted preset file with a missing `linux-clang-core-release` test preset, a MinGW generator, a
   version-pinned compiler name (`g++-13`), a Linux preset without the Linux host condition, a core preset with Qt on,
   a build preset pointing at the wrong configure preset, or a Windows preset inheriting a Linux preset, **When** the
   test checks it, **Then** each planted file fails with a line naming the defect.
3. **Given** a Windows host, **When** `cmake --list-presets` runs, **Then** the file parses and the Windows presets
   are listed as before (the Linux presets are hidden by their host condition).

---

### User Story 2 - Floating point is computed the same way on every compiler (Priority: P1)

Seeded generation must give the same notes on Windows and Linux (reproduction rules: no tolerance for notes). Every
target built with GCC or Clang is compiled without fused multiply-add contraction, and no CMake file or preset turns
on fast-math or host-specific code generation.

**Why this priority**: a contraction or fast-math flag silently changes floating-point rounding and so the notes.

**Independent Test**: `governance.r7_fp_flags` scans the preset file and the CMake files for forbidden flags and
checks that the shared flag function adds `-ffp-contract=off` for GCC and Clang; three planted trees fail.

**Acceptance Scenarios**:

1. **Given** the repository, **When** `governance.r7_fp_flags` runs, **Then** no forbidden flag (`-ffast-math`,
   `-Ofast`, `-funsafe-math-optimizations`, `-march=native`, `-mtune=native`, `/fp:fast`) appears outside comments,
   `-fno-fast-math` is accepted, the GCC/Clang branch of the shared flag function contains `-ffp-contract=off`, and
   the test reports OK.
2. **Given** a planted tree with `-ffast-math` added to a CMake file, **When** the check runs, **Then** it fails
   naming the file and line; the same for a planted `-march=native`, and for a flag file whose `-ffp-contract=off`
   was removed.

---

### User Story 3 - Windows stays exactly as it is (Priority: P1)

The run of record stays on Windows. Adding Linux presets and GCC/Clang flags must not change any Windows preset, the
MSVC flag branch, or any Windows build output.

**Why this priority**: the evidence window forbids build-input changes that alter Windows outputs.

**Independent Test**: the diff of `CMakePresets.json` against the branch base adds entries only; the MSVC branch of
`cmake/MidiGenesisCompilerFlags.cmake` is unchanged; the full Windows Release ctest passes.

**Acceptance Scenarios**:

1. **Given** the change, **When** the preset file is compared with the base revision, **Then** every Windows preset
   entry is byte-identical and only new Linux entries are added.
2. **Given** the Windows Release build, **When** the full Release ctest runs, **Then** it passes, including the
   pinned-output tests and `governance.qt_free_core`.

### Edge Cases

- A Linux host where Qt 6 is not installed: the full presets stop at configure with the existing "Qt 6 not found"
  message; the core presets still configure (Qt OFF).
- A MinGW compiler on Windows: the configure stops with a refusal (no MinGW, CLAUDE.md platform rule).
- Warnings on GCC or Clang that MSVC does not report: the Linux presets build with warnings shown but not fatal until
  the Linux CI job shows a clean build (see Clarifications).
- A CMake comment that mentions `-ffast-math` (for example the note above portable_math.cpp): comments are not
  scanned; `-fno-fast-math` is not a forbidden flag.
- The experiment arm fp-fast-probe passes `CXXFLAGS=/fp:fast` on the command line from `scripts/experiments`; it is
  not a preset or CMake file and is outside the scan.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preset file MUST define configure presets `linux-gcc`, `linux-gcc-core`, `linux-clang` and
  `linux-clang-core`, each using the Ninja Multi-Config generator with the Debug and Release configurations, a
  build directory `build/<preset name>`, and a host condition that hides it on non-Linux hosts.
- **FR-002**: The GCC family MUST name the compilers `gcc` and `g++`, the Clang family `clang` and `clang++`, with no
  version suffix or version pin; no Linux preset may name MinGW.
- **FR-003**: The core configure presets MUST set the Qt build option OFF; the full presets MUST leave Qt discovery to
  the existing order (explicit prefix, `QTDIR` or `MIDIGENESIS_QT_DIR` environment variable, system Qt) with no
  download.
- **FR-004**: For each family the preset file MUST define build presets `-debug`, `-release`, `-core-debug`,
  `-core-release` and `-install` (Release, target install) and test presets `-debug`, `-release`, `-core-debug`,
  `-core-release`, each pointing at the matching configure preset and configuration; the core test presets MUST
  exclude `^(governance|docs)\.` as the Windows core test presets do; test presets keep the Windows execution settings
  (no tests is an error, 16 jobs, 600 s timeout, output on failure).
- **FR-005**: The Linux presets MUST set warnings-as-errors OFF until the Linux CI job (MG-993) records a clean build
  (reversible lead decision).
- **FR-006**: The shared compiler flag function MUST add `-ffp-contract=off` to every target in its GCC/Clang branch;
  its MSVC branch MUST stay byte-identical.
- **FR-007**: No preset or CMake file in scope (the preset file, the top-level CMakeLists.txt, `cmake/*.cmake`, and
  every CMakeLists.txt or `.cmake` file under `src/`, `tools/` and `tests/`) may contain `-ffast-math`, `-Ofast`,
  `-funsafe-math-optimizations`, `-march=native`, `-mtune=native` or `/fp:fast` outside comments.
- **FR-008**: The top-level configure MUST refuse a MinGW toolchain, and MUST name Linux x64 with GCC or Clang as the
  second supported platform instead of warning that it is an unsupported experiment; the MSVC path prints nothing new.
- **FR-009**: CTest `governance.r7_linux_presets` MUST check FR-001..FR-005 on the real preset file, check that every
  Linux preset carries the Linux host condition (directly or through inheritance) and that no non-Linux preset
  inherits a Linux preset, and MUST refuse each planted variant of User Story 1 scenario 2 before checking the real
  file (self-test first).
- **FR-010**: CTest `governance.r7_fp_flags` MUST check FR-006 and FR-007 on the real tree and MUST fail on each of
  the three planted trees of User Story 2 scenario 2 (self-test first).
- **FR-011**: The mg_core Qt-free link check and `governance.qt_free_core` MUST stay platform-neutral and unchanged;
  their running on Linux is left to MG-993 and recorded as unverified here.
- **FR-012**: Every Windows preset entry MUST stay byte-identical; the preset file diff against the branch base adds
  entries only.

### Key Entities

- **Preset family**: a configure preset name (`linux-gcc`, `linux-clang`) plus its `-core` variant and the build and
  test presets derived from it; `cmake/host_platform.cmake` names `linux-gcc` as the default Linux family.
- **Forbidden flag list**: the six flags of FR-007, kept in one place in the check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R
  "^(governance\.r7_linux_presets|governance\.qt_free_core|governance\.r7_fp_flags)$"` passes (3 of 3).
- **SC-002**: `governance.r7_linux_presets` refuses all 7 planted preset files and accepts the real file with 2
  families x (2 configure + 5 build + 4 test) = 22 Linux presets.
- **SC-003**: `governance.r7_fp_flags` refuses all 3 planted trees and reports 0 forbidden flags in the real tree.
- **SC-004**: The preset file diff against the branch base contains only added lines inside the three preset arrays
  (0 changed or removed Windows lines); the full Windows Release ctest passes after the change.
- **SC-005**: Unverified items are listed as unverified in this spec, the plan and the final report: Linux configure
  and build of mg_core, `governance.qt_free_core` on Linux, and GCC/Clang warnings (0 claims of Linux results).

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: Single-config or multi-config generator for Linux? → A: Ninja Multi-Config (Debug and Release from one
  configure), because the L2 gate builds `<family>-debug` and `<family>-release` from the one configure preset
  `<family>`, exactly as on Windows.
- Q: Do the Linux presets pass the Qt prefix themselves (for example `CMAKE_PREFIX_PATH` from an environment
  variable)? → A: No. The existing discovery in `cmake/MidiGenesisQt.cmake` already reads `QTDIR` and
  `MIDIGENESIS_QT_DIR` and then the system Qt, so the presets set nothing and an empty variable never overrides a
  developer's own prefix (FR-003).
- Q: How does `governance.r7_linux_presets` prove the Windows presets are unchanged without git history? → A: It
  checks independence only (every Linux preset hidden off Linux, no non-Linux preset inherits a Linux preset); the
  byte-identity of the Windows entries is shown by the preset file diff against the branch base, recorded in the
  feature's evidence at merge (FR-012, SC-004). A pinned hash of the Windows entries was rejected because it would
  fail every later legitimate Windows preset change.
- Q: What does "refuses MinGW" mean at configure time? → A: When CMake reports a MinGW toolchain (`MINGW`), the
  configure stops with a fatal message naming the platform rule; MSVC and Linux GCC/Clang configure as before
  (FR-008).

## Assumptions

- The preset names follow L2's assumption (`linux-gcc`, `-release`, `-debug`, `-core`, `-core-release`,
  `-core-debug`, `-install`); Clang mirrors them as `linux-clang*`.
- CMake 3.25 or later and Ninja are present on the Linux host (the preset file version 6 needs CMake 3.25).
- sccache is not enabled in the Linux presets; the Linux CI job (MG-993) may opt in where it is already installed.
- Linux tests use dev fixtures only and the run of record stays on Windows (round7-plan.md section 3 (c)).
- Windows-only tests and Linux test-path fixes are groups L3/L4 (MG-989..993), not this feature.
