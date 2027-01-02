# Feature Specification: Every release tool is exercised, not only install and SBOM (MG-2954)

**Feature Branch**: `feat/done-main-0102` (ledger id MG-2954; written after the fact: the tests were already on main)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2954, an addition to passed MG-856: "Inspect attribution, executable dependency closure, SBOM, of[...]" (the ledger's title is cut off). AC-1: the no-Python install/SBOM contract "cannot establish every listed release utility". AC-2: the install and SBOM probe exercises "a subset of the requested release chain". AC-3: the two probes "do not by themselves exercise all requested release tools".

## Clarifications

### Session 2027-01-02

Answered by the author with a default that can be changed.

- Q: Which tools are "every listed release utility"? → A: the four that MG-856 lists: Qt attribution, package check, SBOM, distribution check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each release tool can fail on its own (Priority: P1)

A maintainer who prepares a package relies on four tools: the Qt attribution page, the package check (files, needed
libraries, start of the programs), the SBOM and the distribution claims check. One install test covers part of them. A
fault in any one tool must turn a test red.

**Why this priority**: it is the whole request; the three acceptance points say the same thing about the same gap.

**Independent Test**: run the tests of one tool alone; its planted faults are refused.

**Acceptance Scenarios**:

1. **Given** a synthetic package, **When** the install, package check and SBOM steps run without Python, **Then** the three
   outputs equal the kept reference files.
2. **Given** a package in which a program needs a library that is not there, **When** the package is checked, **Then** the
   missing library is named.
3. **Given** a package with an unknown library, a SoundFont or a model file, or a source file under another license,
   **When** the SBOM is made, **Then** it is refused and the file is named.
4. **Given** the register of distribution claims with one planted defect per rule, **When** it is checked, **Then** each
   defect is refused.
5. **Given** a packaged program that Windows cannot start, **When** the package is checked, **Then** the status is reported.

### Edge Cases

- A ZIP with two top-level folders or a member outside its folder is refused.
- A missing package folder is an error, not an empty SBOM.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Qt attribution, package check, SBOM and distribution check MUST each have at least one test with a planted
  fault that runs in the gate.
- **FR-002**: The package check MUST follow the libraries that the packaged programs need and name a missing one.
- **FR-003**: The start of the packaged programs MUST be tried with a clean search path, and an abnormal end reported.
- **FR-004**: The list of tools and their tests MUST be written down in this feature, so that "covered" can be checked.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 tools have a test in the gate's log, passed, that includes a planted fault.
- **SC-002**: Only the SBOM rests on the install test, which holds its planted refusals; the other three tools each have
  a test of their own.

## Assumptions

- "Every listed release utility" is read as the four tools that MG-856 lists. The ledger's title is cut off after "SBOM, of",
  and its full source text is not on main.
- The long SBOM self-test walks the whole repository and runs outside the gate (`governance.sbom`, CI or by name). The
  gate's SBOM proof is the reference file and the refusals inside the install test.
- `governance.distribution` is outside the gate too; the same self-test runs in the gate under the name of MG-1738.
- The tools belong to MG-856, the loader status to MG-3785, the packaged start to MG-1734. Starting the real package is the
  release step's work, not this feature's. No tool changes here.
