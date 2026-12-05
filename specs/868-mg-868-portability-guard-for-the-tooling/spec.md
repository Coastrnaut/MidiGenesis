# Feature Specification: Portability guard for the tooling

**Feature Branch**: `feat/mg-868-tooling-portability-guard`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-868 (R6-292) Portability guard for the tooling. Why: theme T34 (Portable C++
tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the
MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the tooling stays portable as it is written.
Acceptance: a planted windows.h include in tools/ and a planted `powershell` call in a CTest driver each fail the
guard; the current tooling passes; tests named here pass. Failure that must be detectable: a Windows API or shell call
enters the tooling unnoticed."

## Context

The owner asked (2026-12-04, docs/lab/process/scripts-consolidation-plan.md) that repository tooling be portable:
standard C++20 plus CMake and CTest only, with no Windows-only headers, COM, .NET, Win32 calls, `cmd` or `powershell`
in the new code or its CMake. Running programs, timeouts, logs and hashes go through CMake and CTest. Round 6 features
MG-836..MG-867 move the old Python and PowerShell tools into the `mg_repo_check` and `mg_ledger` programs and CMake
scripts. Nothing yet stops a later change from bringing a Windows API or a shell call back. This feature adds a
repository check that holds the rule as the tooling is written.

The guarded area ("the tooling") is:

- everything under `tools/` (C++ sources and headers, CMake files, and any script file);
- `tests/oracles/` (the independent oracles);
- the top-level CMake modules and scripts `cmake/*.cmake` (the owner-only scripts in `cmake/owner/` are excluded);
- the CTest drivers: every CMake file under `tests/` (test registrations and the `cmake -P` scripts tests run), plus
  the C++ helper programs in `tests/repo_check/drivers/`.

A "hit" is one of: a Windows or COM header include, a `#import`/`#using` directive or MSVC library pragma, a Win32 or
COM API call, a shell-launching call (`system`, `popen` and their CRT variants, process spawn/exec families), a
`cmd /c`, `cmd.exe`, `powershell` or `pwsh` program call (or another Windows-only command-line program such as
`wmic`, `taskkill`, `tasklist`, or a `.ps1`/`.bat`/`.cmd`/`.vbs` script run as a command) in CMake, a Windows-only CMake command (registry queries,
`include_external_msproject`), a Windows system import library linked from the tooling's own CMake (tools/,
tests/oracles/, tests/repo_check/, cmake/; which system libraries a product test program under tests/ links is product
build, not tooling), or a Windows shell script file
(`.ps1`, `.psm1`, `.bat`, `.cmd`, `.vbs`) in the guarded area. Comments and text that merely state the rule (for
example "no cmd or powershell") are not hits; text inside C++ string literals is data (checks legitimately carry the
patterns they detect) and is not a hit, because a real call needs one of the launching functions, which is a hit. A
script file named in CMake counts as a command only as a one-word argument outside the path-data commands (`file`,
`if`, `string`, `message` and the like); a sentence or a path that is only read or tested is data.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A Windows API enters the tooling and the guard fails (Priority: P1)

A developer or agent adds `#include <windows.h>` (or a Win32 call, or a shell-launching call) to a C++ file under
`tools/`. The batch gate runs `governance.r6_tooling_portable`, which fails and names the file, the line and the rule.

**Why this priority**: this is the failure the feature exists to detect.

**Independent Test**: the planted cases of `governance.r6_tooling_portable_selftest` (a temporary tree with the planted
file) fail the check with the expected file, line and rule.

**Acceptance Scenarios**:

1. **Given** a tree whose `tools/x/planted.cpp` contains `#include <windows.h>`, **When** the guard runs, **Then** it
   exits 1 and reports `tools/x/planted.cpp:<line>` with rule `win-header`.
2. **Given** a C++ file under `tools/` that calls `CreateProcessW(...)` or `CoCreateInstance(...)`, **When** the guard
   runs, **Then** it exits 1 with rule `win32-call`.
3. **Given** a C++ file under `tools/` or `tests/oracles/` that calls `std::system(...)`, `popen(...)` or `_wpopen(...)`,
   **When** the guard runs, **Then** it exits 1 with rule `shell-launch`.
4. **Given** a C++ file with `#import "x.tlb"` or `#pragma comment(lib, "ole32")`, **When** the guard runs, **Then**
   it exits 1 with rule `import-directive` or `msvc-pragma-lib`.

---

### User Story 2 - A shell call enters a CTest driver and the guard fails (Priority: P1)

A developer or agent writes `execute_process(COMMAND powershell -NoProfile ...)` in a CTest driver (or `cmd /c`,
`cmd.exe`, `pwsh`, a registry query or a Windows import library in the guarded CMake). The guard fails and names the
file, the line and the rule.

**Why this priority**: shell calls in CMake are the second half of the owner's portable rule.

**Independent Test**: planted CMake cases of the self-test.

**Acceptance Scenarios**:

1. **Given** a tree whose `tests/x/driver.cmake` contains `execute_process(COMMAND powershell -NoProfile -File a.ps1)`,
   **When** the guard runs, **Then** it exits 1 and reports `tests/x/driver.cmake:<line>` with rule `shell-command`.
2. **Given** a guarded CMake file with `execute_process(COMMAND cmd /c dir)` or `"C:/Windows/System32/cmd.exe"` as a
   command, **When** the guard runs, **Then** it exits 1 with rule `shell-command`.
3. **Given** a guarded CMake file with `cmake_host_system_information(RESULT r QUERY WINDOWS_REGISTRY "HKLM/X")` or
   `include_external_msproject(...)`, **When** the guard runs, **Then** it exits 1 with rule `win-cmake`.
4. **Given** a guarded CMake file with `target_link_libraries(t PRIVATE ws2_32)`, **When** the guard runs, **Then** it
   exits 1 with rule `win-import-lib`.
5. **Given** a file `tools/x/run.ps1` or `tests/oracles/x.bat`, **When** the guard runs, **Then** it exits 1 with rule
   `shell-script-file`.

---

### User Story 3 - Rule statements and the current tooling pass (Priority: P1)

The gate runs the guard on the current tree; it passes. Comments that state the rule, `_WIN32` conditionals that only
choose portable behaviour, manifest keys such as `"powershell": "not used"` and patterns inside C++ string literals are
not hits. The few files that genuinely need the operating system are on an explicit allowlist, each with a reason.

**Why this priority**: a guard that fails on the current tree or on rule comments would be switched off.

**Independent Test**: `governance.r6_tooling_portable` passes on the repository; planted non-hit cases of the
self-test pass.

**Acceptance Scenarios**:

1. **Given** the current repository tree, **When** `governance.r6_tooling_portable` runs, **Then** it exits 0 and prints
   `tooling portable: OK` with the number of files scanned and the allowlisted hits.
2. **Given** a tree with the comments `// no windows.h, no Win32 calls`, `# Portable: no cmd or powershell` and
   `#[[ cmd /c is forbidden ]]`, **When** the guard runs, **Then** it exits 0.
3. **Given** a tree with `#if defined(_WIN32)` choosing a line ending, a C++ string literal `"powershell -NoProfile"`
   used as test data, and `string(APPEND t "\"powershell\": \"not used\"")` in CMake, **When** the guard runs, **Then**
   it exits 0.
4. **Given** an allowlisted file that hits one of its allowed rules, **When** the guard runs, **Then** it exits 0 and
   lists the hit as allowed with its reason; **Given** the same file hitting a rule its entry does not allow, **Then**
   it exits 1.
5. **Given** a permanent allowlist entry whose file no longer exists or no longer hits, **When** the guard runs,
   **Then** it exits 1 with `stale allowlist entry` (the allowlist stays as small as the tree needs).

### Edge Cases

- A file outside the guarded area (for example `src/` or `scripts/owner/hyperv-clean-vm.ps1`) is never scanned.
- `cmake/owner/` files are excluded by scope, recorded with a reason in the allowlist table.
- A line-continued directive (`#include \` + newline) and raw string literals spanning lines keep correct line numbers.
- Member calls such as `obj.system(...)` or identifiers such as `GATE_ENV_POWERSHELL` and a CMake variable named
  `cmd` are not hits.
- A temporary allowlist entry (for a file another in-flight feature removes) does not fail when its file is gone.
- The list of files comes from the CTest driver (git file list); without it the tree is walked.
- Unreadable file: reported as an input error (exit 2), never silently skipped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository check `tooling-portable` (CTest `governance.r6_tooling_portable`) MUST scan the guarded
  area defined in Context and exit 1 with one `DEFECT <file>:<line> [<rule>] <text>` line per hit outside the
  allowlist (and one `DEFECT <file>:1 stale allowlist entry (<rules>)` line per stale permanent entry); exit 0
  otherwise, listing each allowlisted hit as `ALLOWED <file>:<line> [<rule>] <text> (<reason>)` and each unused temporary entry as
  `RESOLVED <file>`, then `tooling portable: OK (<n> files, <a> allowlisted hits)`; exit 2 when a guarded file cannot
  be read. These are the existing mg_repo_check exit codes; no new code is introduced.
- **FR-002**: The check MUST recognise the hit rules `win-header`, `import-directive`, `msvc-pragma-lib`,
  `win32-call`, `shell-launch` (C++), `shell-command`, `win-cmake`, `win-import-lib` (CMake) and `shell-script-file`
  (any file), as defined in Context.
- **FR-003**: The check MUST ignore C++ and CMake comments (line and block/bracket comments), C++ string and character
  literal contents, and `_WIN32`/`WIN32` conditionals that only select behaviour.
- **FR-004**: The allowlist MUST be explicit and in the check's source: whole files only (no directories), each entry
  naming the rules it allows and a reason. Permanent entries that are stale fail the check; temporary entries name the
  feature that removes them and do not fail when resolved. Separately from the allowlist, the check documents its
  out-of-scope exclusions `cmake/owner/` and `scripts/owner/hyperv-clean-vm.ps1` with their reasons; these are never
  scanned, so they are scope boundaries, not allowlist entries, and the whole-file rule does not apply to them.
- **FR-005**: The self-test (CTest `governance.r6_tooling_portable_selftest`) MUST plant at least one hit per rule
  (including a `windows.h` include in `tools/` and a `powershell` call in a CTest driver) and the non-hit cases of
  User Story 3, and pass only when every case gives the expected verdict.
- **FR-006**: The check MUST be standard C++20 inside `mg_repo_check` (Qt-free, offline with zero outbound
  connections and no provider contact or spend (0 USD), starts no process, writes nothing to the repository) and finish
  in under 5 seconds on the repository on the gate machine.
- **FR-007**: The evidence file `.autonomy/evidence/MG-868/portability.md` MUST record the scan result on the merged
  tree, the allowlist with reasons, and every hit found in the current tree with its disposition (allowlisted, made
  portable or follow-up). The scan is re-run after the final merge of main so tooling added by features that merged
  meanwhile (MG-856, MG-858, MG-859, MG-860, MG-864, MG-867) is covered; every new hit is reported. Evidence files carry
  no credentials and no user home paths (paths are repository-relative).

### Key Entities

- **Hit**: file, line, rule id, matched text.
- **Allowlist entry**: file path, allowed rule ids, reason, kind (permanent, temporary with successor feature, or
  out-of-scope exclusion).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted hit cases (at least one per rule, 9 rules) fail the guard with the expected rule,
  and 100% of the planted non-hit cases pass.
- **SC-002**: The guard passes on the current tree with an allowlist of at most 5 permanent file entries.
- **SC-003**: Both named tests are listed by the test-count check (2 of 2) and pass in the Release suite.
- **SC-004**: The guard completes in under 5 seconds on the repository.

## Assumptions

- Lead decision (reversible): `tools/repo_check/checks/offline_probe_os.cpp` is allowlisted (MG-857: the offline
  observer must read the OS connection and process tables, which portable C++ cannot; the Win32 calls stay confined to
  this one file with a non-Windows stub reporting "observer unavailable"), together with
  `tools/repo_check/CMakeLists.txt` for the import libraries that file needs.
- Lead decision (reversible): `tools/ledger/process.cpp` is allowlisted for `shell-launch`: C++20 has no process API,
  and mg_ledger starts git through the C library `popen` in this one file (MG-837). Moving git calls out of mg_ledger is
  a follow-up, not part of this feature.
- `_WIN32` conditionals that only emulate platform behaviour (case-insensitive globbing, line endings) are portable C++
  and not hits.
- The two MusicXML XSD test drivers that still call PowerShell (tests/cmake/musicxml_xsd_test.cmake,
  tests/cmake/mcp_musicxml_xsd_test.cmake) and the two registrations that pass scripts/validate_musicxml.ps1 to them
  (tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt) are replaced by MG-860; they held temporary allowlist entries
  naming MG-860 until MG-860 merged (2026-12-05), after which the entries reported RESOLVED and were removed.
- Out of scope (P2): Debug builds, src/ product code, the ledger, docs/lab/paper/, pushes and releases.
