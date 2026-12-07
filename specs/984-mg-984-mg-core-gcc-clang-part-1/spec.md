# Feature Specification: mg_core part 1 portable for GCC and Clang (core, midi, mgl, theory, export)

**Feature Branch**: `feat/mg-983-985-linux-build` (group L1; spec directory `specs/984-mg-984-mg-core-gcc-clang-part-1`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-984 (Round 7 L1): Portable fixes in src/core, src/midi, src/mgl, src/theory and
src/export so they build warning-clean with GCC and Clang; scheduled after G3 and G5a merge, since it touches their
folders. Determinism criteria (lead decision 2026-12-06). Platform seams leave Windows dev outputs byte-identical;
Linux CI and tests use dev fixtures only; the run of record stays on Windows. Acceptance: Windows Release outputs
byte-identical on the dev fixtures (pinned note and SMF hashes); Linux build of these libraries warning-clean; tests
named here pass; `ctest --preset windows-msvc-release -R \"^(core\.r7_linux_build_part1)$\"` passes."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, group L1 and section 3 (c). Predecessors:
MG-983 (same branch), MG-919 (G3, not yet on main at specify time) and MG-926 (G5a, on main).

**Verification limit (stated plainly)**: this host has no GCC, Clang or CMake on Linux and nothing may be installed.
The fixes are made by review against the rules below. A Linux build of these libraries and its warning state are
**unverified** by this feature and are first exercised by the Linux CI job (MG-993). This feature never claims a
warning-clean Linux build; the plan's "warning-clean" acceptance item is recorded as unverified until MG-993.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Part 1 sources carry no Windows-only or MSVC-only code (Priority: P1)

The Linux build (MG-993) compiles the same sources. Any Windows header, MSVC-only keyword or pragma, Microsoft
secure-CRT function, or platform macro without a portable branch in part 1 would stop that build. Part 1 must have
none, except a short allowlist of files whose platform-macro uses each have a portable alternative branch.

**Why this priority**: these constructs fail the Linux build outright.

**Independent Test**: `core.r7_linux_build_part1` scans the part 1 directories and reports 0 findings; a planted
case for each rule is caught first.

**Acceptance Scenarios**:

1. **Given** the part 1 sources, **When** the scan runs, **Then** it reports no Windows header, no MSVC-only
   construct, no secure-CRT or other Microsoft-only CRT name, and no platform macro outside the allowlist.
2. **Given** a planted source text with one violation per rule (a Windows header, an MSVC keyword, an MSVC pragma, a
   Microsoft CRT name, an unlisted platform macro, a missing standard header), **When** the scan checks it, **Then**
   each planted text is reported with its rule; a planted text whose violation sits only in a comment or a string
   literal is not reported.

---

### User Story 2 - Every standard-library name has its header (Priority: P1)

MSVC's standard library includes many headers from others, so code that uses, for example, `std::tuple` or
`std::isdigit` without including its header compiles on Windows and fails with libstdc++ or libc++. In part 1 every
standard-library name on the checked list must come from its own standard header, included by the file itself or by a
project header it includes.

**Why this priority**: missing headers are the most common cause of a first Linux build failing.

**Independent Test**: the same scan's header rule reports 0 findings on part 1; the planted missing-header case is
caught.

**Acceptance Scenarios**:

1. **Given** part 1 after the fixes, **When** the header rule runs, **Then** every listed name used in a file is
   covered by its header in the file's include closure (project headers followed, standard headers not expanded).
2. **Given** review found 27 candidate sites before the fixes, **When** the fixes land, **Then** each site gets the
   direct include, and nothing else in those files changes.

---

### User Story 3 - Windows outputs stay byte-identical (Priority: P1)

Adding includes must not change what the Windows build produces. Pinned hashes of dev-fixture outputs taken from the
unchanged base build prove it.

**Why this priority**: the run of record stays on Windows; any output change there is a regression.

**Independent Test**: `core.r7_linux_build_part1` recomputes the dev-fixture output hashes and compares them with the
pins taken before any part 1 source changed.

**Acceptance Scenarios**:

1. **Given** the dev fixtures in `tests/fixtures/mgl` (the compile fixtures and the format fixtures), **When** the
   test compiles each compile fixture to canonical MIDI and formats each format fixture to canonical MGL text,
   **Then** every SHA-256 equals its pin.
2. **Given** a planted change to one output byte, **When** it is compared, **Then** the comparison fails naming the
   fixture.

### Edge Cases

- Sources added by other groups (G3, MG-919) after specify time: the scan covers whatever part 1 files exist after
  the final `git merge main`, so new files are checked then and fixed in this feature if needed.
- A platform macro used only to report the compiler (build provenance, package environment): allowed in the allowlist
  because each use has a portable branch; the reported value is environment metadata, not musical output.
- A violation inside a comment or a string literal (for example a diagnostic message naming a header): not reported.
- A non-Windows host: the pins are compared on every platform; a mismatch there is a cross-platform finding handled
  by MG-985's rules (fix in its own feature MG-994..999), never by changing a Windows pin.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Part 1 is every `.h` and `.cpp` file under `src/core`, `src/midi`, `src/mgl`, `src/theory`,
  `src/export` and `include/midigenesis/{core,midi,mgl,theory,export}`, except the platform seam header
  `include/midigenesis/core/platform.h` (MG-986, the one place for platform conditionals).
- **FR-002**: Part 1 MUST include no Windows-only header (`windows.h`, `io.h`, `direct.h`, `conio.h`, `tchar.h`,
  `intrin.h`, `process.h`, `share.h`, Winsock and shell headers).
- **FR-003**: Part 1 MUST use no MSVC-only construct: `__declspec`, `__forceinline`, `__int64`, `__assume`,
  `__debugbreak`, `#pragma warning`, `#pragma comment`.
- **FR-004**: Part 1 MUST use no Microsoft-only CRT name (secure `_s` functions such as `sprintf_s`, `strcpy_s`,
  `fopen_s`, `localtime_s`, `gmtime_s`; and `_stricmp`, `_strnicmp`, `_wfopen`, `_popen`, `_pclose`, `_fileno`,
  `_isatty`, `_access`, `_mkdir`, `_getcwd`, `_snprintf`, `_itoa`, `_countof`, `_byteswap_*`, `_BitScan*`).
- **FR-005**: `_WIN32`, `_WIN64`, `_MSC_VER` and `__MINGW*` MAY appear only in allowlisted files where each use has a
  portable alternative: `src/core/build_provenance.cpp`, `src/core/portable_math.cpp`, `src/export/package.cpp`. An
  allowlist entry whose file no longer uses a platform macro is itself a finding (stale entry).
- **FR-006**: Every standard-library name on the checked list (containers, algorithms, utilities, numeric, text,
  streams and C library names, each mapped to its header) used in a part 1 file MUST be covered by its header in the
  file's include closure (the file and the project headers it includes, transitively).
- **FR-007**: Every site the final header map reports (review found 27 candidates with an exploratory map; the
  `std::size_t` and `std::initializer_list` candidates drop out under the Clarifications decision) MUST get the direct
  standard include; the fixes add include lines only.
- **FR-008**: Comments and string or character literals MUST NOT be scanned.
- **FR-009**: CTest `core.r7_linux_build_part1` (Qt-free, in the core test runner) MUST run the planted self-test
  first (one planted text per rule of FR-002..FR-006 caught, plus one comment/literal-only text not reported), then
  scan part 1, then compare the dev-fixture output hashes with their pins; it reports OK only when all three pass.
- **FR-010**: The pins MUST be taken from the Windows Release build of the base revision before any part 1 source
  changes, recorded in the test source with that revision, registered in `tests/fixtures/pins-manifest.json` as
  determinism pins, and compared on every platform.
- **FR-011**: Windows Release outputs MUST stay byte-identical: the pinned hashes pass and the full Windows Release
  ctest passes after the fixes.

### Key Entities

- **Rule**: one of win-header, msvc-construct, ms-crt, platform-macro, std-header; each finding names file, line and
  rule.
- **Header map**: standard-library name pattern to header (with C-header equivalents such as `<stdint.h>` for
  `<cstdint>`), shared with MG-985.
- **Pin**: fixture file and output kind (SMF or canonical MGL) to SHA-256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(core\.r7_linux_build_part1)$"` passes.
- **SC-002**: The scan reports 0 findings over part 1 and catches 6 of 6 planted rule cases plus leaves the
  comment/literal case unreported.
- **SC-003**: All 4 pinned dev-fixture hashes (2 SMF, 2 canonical MGL) match
  on Windows after the fixes; the full Windows Release ctest passes.
- **SC-004**: The fix diff in part 1 sources consists of added `#include` lines only (0 other changed lines).
- **SC-005**: The spec, plan and report state the Linux build and its warning state as unverified until MG-993
  (0 claims of Linux results).

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: Which standard names are on the checked list? → A: The names whose headers MSVC commonly pulls in transitively
  but libstdc++/libc++ do not guarantee (algorithms, `<tuple>`, `<functional>`, `<cctype>`, `<cstdio>`, `<iterator>`
  helpers, `<exception>`, `<sstream>`, `<iomanip>`, `<cmath>`, `<numeric>`, `<limits>`, containers, `<optional>`,
  `<variant>`, `<memory>` and others); `std::size_t` and `std::initializer_list` are left out because the standard
  makes them available through the container and C-library headers every such file already includes.
- Q: Which dev fixtures are pinned? → A: `tests/fixtures/mgl/compile/exact.mgl` and `reference.mgl` (compiled to
  canonical MIDI, SMF SHA-256 each) and `tests/fixtures/mgl/format/extended.loose.mgl` and `extended.canonical.mgl`
  (formatted to canonical MGL text, SHA-256 each): 4 pins, all existing dev fixtures, no registered evaluation input
  and nothing from out/r6-holdout (FR-010).
- Q: How does the test find the sources it scans? → A: CTest passes the repository root as an argument; the scan
  walks the part 1 directories under it in sorted order, and a missing directory is a failure, not a pass (FR-009).
- Q: How is a quoted include that does not resolve to a repository file treated? → A: It is ignored for the closure
  (it cannot supply a standard header); angle-bracket includes are standard headers and are not expanded (FR-006).

## Assumptions

- Adding a standard include never changes MSVC's generated code for code that already compiled (the declarations were
  already visible); the pins prove it on the dev fixtures.
- The scan is a heuristic review aid, not a compiler: passing it does not prove a Linux build succeeds (SC-005).
- Part 2 (generators, analysis, evolution, composer) is MG-985 and reuses this scan.
