# Feature Specification: Release tools in portable C++: Qt attribution at install, package check, SBOM and distribution check

**Feature Branch**: `feat/mg-856-release-qt-attribution`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-856 (R6-281) Release tools: Qt attribution at install, package check, SBOM and distribution. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: packaging needs only CMake and the C++ tools. Acceptance: an install with Python removed from PATH succeeds and writes the same attribution page, SBOM and package report as before (byte comparison recorded); the listed tests keep names and verdicts; tests named here pass. Failure that must be detectable: an install needs Python or a release file changes."

## Clarifications

### Session 2026-12-04

- Q: Is Qt documentation still needed? → A: Yes, as today (owner OD-3); only the tool that reads it changes.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Install and package without Python (Priority: P1)

A maintainer (or an agent running the release regression on the owner's behalf) builds MidiGenesis and runs the
install step or the ZIP packaging step on a machine that has CMake and the compiler but no Python. The install
writes the complete Qt third-party attribution page (owner decision OD-3) exactly as before; an unmapped Qt DLL or
plugin still stops the install so that a new module always gets a license review.

**Why this priority**: the install step is the only place where the release currently needs Python; removing that
dependency is the behaviour this feature exists for.

**Independent Test**: `governance.r6_install_without_python` runs the install-time attribution step, the SBOM
generator and the package check on a fixed synthetic install tree with Python removed from PATH and compares the
three outputs byte for byte with golden files produced by the former Python tools.

**Acceptance Scenarios**:

1. **Given** a deployed install tree and the Qt documentation installed with Qt, **When** the install step runs
   with no Python on PATH, **Then** it succeeds and writes `share/midigenesis/licenses/Qt-third-party-attributions.html`
   byte-identical to the page the former Python tool wrote for the same tree.
2. **Given** an install tree that ships a Qt DLL or plugin with no attribution mapping, **When** the install step
   runs, **Then** it stops with a failure naming the file and writes no page.
3. **Given** an install tree and the same creation timestamp, **When** the SBOM is generated without Python,
   **Then** the SPDX document is byte-identical to the former Python output, and an unmapped shipped file still
   exits 1 with `HOLD DISTRIBUTION`.
4. **Given** an install tree, **When** the package check runs without Python and writes its package report
   (manifest), **Then** the report is byte-identical to the former Python output for the same tree and argument.
5. **Given** the install rules, **When** they are read, **Then** they contain no Python lookup or Python call
   (an install that needs Python is detectable).

---

### User Story 2 - Release checks keep their names, verdicts and wording (Priority: P1)

The lead's gate, CI and the release regression keep running `governance.qt_attribution`, `governance.sbom` and
`governance.distribution`. After the port these tests run the C++ subcommands of `mg_repo_check` and refuse the
same planted defects with the same defect wording that the former harnesses matched.

**Why this priority**: a missing attribution, an unmapped shipped file, a lost license text or an unresolved
distribution claim must still fail; release compliance (MIT for MidiGenesis, Qt LGPL texts, the VC++ runtime under
OD-2, FFmpeg) may not weaken.

**Independent Test**: each named test runs the subcommand on the live tree and its self-test on every planted case
of the former harness; `governance.r6_repo_check_batch_parity` checks the committed parity record.

**Acceptance Scenarios**:

1. **Given** the current repository, **When** `governance.distribution` runs, **Then** it passes with
   `problems: 0` and lists open owner decisions, owner holds (OD-4) and pending human validation as before.
2. **Given** a planted defect of any former harness case (uncovered Qt plugin or DLL, unknown Qt file, page without
   license text, removed component section, stale documentation page, missing page, missing required program,
   unmapped SBOM file, model weights or SoundFont, foreign license text in source, unresolved claim, missing
   notice statement, bundled optional asset, missing or empty license text, stale notices, SBOM mismatch),
   **When** the self-test runs, **Then** the new tool refuses it with the same exit code and defect line as the
   former tool.
3. **Given** the test list before and after the change, **When** `ctest -N` is compared, **Then** every former
   name is still present and the only added name is `governance.r6_install_without_python` (diff recorded).
4. **Given** each replaced Python file, **When** it is deleted, **Then** its C++/CMake replacement has been run
   beside it on the current tree and on every planted case and both verdicts are recorded.

---

### User Story 3 - Gate and release steps call the new tools (Priority: P2)

The gate's `package-check` and `zip-check` steps (and the release regression's package check) run the package
check without Python, including the ZIP extraction and the clean-PATH launch checks.

**Why this priority**: once the Python files are deleted, every caller must reach the replacement.

**Independent Test**: the gate driver prints the new command for the package steps; the package-check driver's
ZIP and launch handling is exercised by `governance.r6_install_without_python` on a synthetic tree.

**Acceptance Scenarios**:

1. **Given** a ZIP with an unsafe path or more than one top-level directory, **When** the package check runs on
   it, **Then** it fails with the former messages.
2. **Given** a passing package and `--launch`, **When** launch checks run, **Then** each program runs with a PATH
   holding only the package `bin` directory and the system directories, and an unexpected exit code is a problem.

### Edge Cases

- Qt documentation folder missing at install time: the install warns that the page was not generated and the
  package check fails on the missing page (unchanged behaviour).
- The C++ tools were not built (tests disabled): same warning; the package check fails (no silent pass).
- A file that is refused as a not-shipped asset is never read (it may be a key file).
- Non-ASCII text in documentation titles: escaped the same way as before (`\uXXXX` in the embedded record).
- Developer-path markers: a home-folder path in a shipped config file is refused (no user name is written in the
  repository).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The install step MUST generate the Qt third-party attribution page using only CMake and the C++
  tools; the install rules MUST NOT look up or call Python.
- **FR-002**: The generated attribution page MUST be byte-identical to the former output for the same install tree
  and documentation; an unmapped Qt DLL or plugin or a documentation page without license text MUST refuse
  generation and write nothing.
- **FR-003**: `mg_repo_check qt-attribution check` MUST refuse a missing page, an uncovered shipped Qt file, a
  listed file that is not shipped, a missing module or component section, a component without license text and,
  with the documentation folder, a page added, removed or changed since generation.
- **FR-004**: `mg_repo_check sbom` MUST write the same SPDX 2.3 document as before (repository and package modes)
  and exit 1 with the `UNRESOLVED` list and `HOLD DISTRIBUTION` for an unmapped shipped file, model weights,
  SoundFonts, debug files or third-party license text in source.
- **FR-005**: The package check MUST keep every former rule (required programs, Qt and VC++ runtime DLLs, platform
  and SQLite plugins, notices and license texts, excluded components, forbidden suffixes, developer paths,
  attribution coverage, ZIP safety, clean-PATH launch checks) and write the same package report.
- **FR-006**: `mg_repo_check distribution` MUST keep every former refusal (claim register, owner decisions,
  notices, LGPL and written-offer sections, e-mail addresses, package assets, license texts, stale notices,
  families, SBOM agreement) and the same report, exit codes 0/1/2.
- **FR-007**: `governance.qt_attribution`, `governance.sbom` and `governance.distribution` MUST keep their names and
  run the new tools; the planted cases of their former harnesses MUST run in the new self-tests.
- **FR-008**: `governance.r6_install_without_python` MUST run the install-time attribution step, the SBOM and the
  package check with Python removed from PATH on a fixed synthetic tree and compare the outputs byte for byte with
  committed golden files. "Python removed from PATH" means the child processes run with a PATH that holds only
  the CMake program folder (plus the system folders for launch checks); no Python interpreter can be found.
- **FR-009**: A parity record MUST list, for every replaced file, the old and new verdict on the current tree and
  on every planted case; `governance.r6_repo_check_batch_parity` MUST pass; each old file MUST be deleted in the
  same commit that switches its test registration, and no `ctest -N` name MUST be lost (the one added name is
  `governance.r6_install_without_python`).
- **FR-010**: The new code MUST be portable standard C++20 plus CMake/CTest, Qt-free, offline, with no
  Windows-only headers or calls and no `cmd` or `powershell`; nothing is downloaded, tagged, published or
  uploaded (release on hold, OD-4).
- **FR-011**: Release compliance MUST NOT weaken: the Qt LGPL and GFDL texts, the FFmpeg LGPL text, the VC++ runtime
  (OD-2), the generated attribution page and the MIT LICENSE stay required, and a missing attribution, license text
  or notice still fails a check.
- **FR-012**: No credentials and no user home paths (for example `C:/Users/<name>`) appear in committed files,
  evidence logs included; planted cases run in folders under the slot and outputs are redacted before commit.

### Key Entities

- **Attribution page**: HTML page with every third-party component of the shipped Qt modules and an embedded
  machine-readable record (shipped files, modules, components, source page hashes).
- **SBOM**: SPDX 2.3 JSON document of the repository source and the installed package.
- **Package report**: JSON manifest of the installed tree (files with size and SHA-256, launch checks, problems).
- **Distribution report**: JSON summary of claim status counts, open decisions, holds and problems.
- **Parity record**: per replaced file, the old and new exit code, defect count and defect digest per case.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: An install run with Python removed from PATH completes with exit 0 and writes the attribution page;
  the page, the SBOM and the package report equal the former outputs byte for byte (3 of 3 files equal, recorded
  in `.autonomy/evidence/MG-856/`).
- **SC-002**: 100% of the parity cases (current tree plus every planted case) give equal verdicts for old and new
  tools; deviations are listed and justified in the parity record.
- **SC-003**: The test list before and after loses no name and gains only `governance.r6_install_without_python`;
  the 5 named tests pass in the Release suite.
- **SC-004**: 0 Python files remain on the packaging path (the four tools and three harnesses are deleted).

## Assumptions

- Qt documentation stays required at install time (owner decision OD-3, see Clarifications); only the tool that reads it changes.
- The feature is offline only, zero outbound connections, 0 USD; no provider is contacted (see Clarifications).
- The release stays on hold (OD-4): no tag, release, upload or publication.
- The former Python tools are the reference for byte identity; intentional wording updates that only rename the
  tool in a hint are recorded as deviations.
- The release regression runner and the offline probe are ported later (MG-857/858); this feature only switches
  their package-check command line.
