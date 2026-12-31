# Feature Specification: The package check names how a program really ended

**Feature Branch**: `feat/g18-audit-faults-3` (ledger id MG-3785, spec folder `specs/3785-mg-3785-package-check-loader-status`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-3785; ledger notes "Research 2026-12-25 (outside read, group YHH)", three sentences, binding here; finding R4 of MG-1734. Follows MG-1734.

## Background (facts at 50381219bd)

The package check starts every shipped program once, with only the package and Windows in reach. A program that lacks a DLL never starts: Windows ends it
with the status 0xC0000135. The check starts programs through a helper that turns every such end into exit code 1. The line in the report reads "exited 1:"
and nothing says what is wrong or which file is missing.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Which ends are a "status"? → A: Codes of 0xC0000000 and above (research). They are written as their decimal number; the line ends with the hex number.
- Q: Which words go with it? → A: Only 0xC0000135 gets words: "a DLL it needs was not found" (research), then the names of the DLLs, where they can be found.
- Q: How is the DLL found? → A: From the lists of needed DLLs in the program and in the package's own DLLs. A DLL that is neither in the package's program folder nor
  part of Windows is missing. DLLs that a program loads later, on its own, aren't in question: they don't stop the start.
- Q: What counts as part of Windows? → A: What the checking machine has in its System32 folder, and the names that Windows resolves by itself (`api-ms-win-…`, `ext-ms-…`).
  A DLL that another product put into System32 counts too: the program starts with it, so it isn't what stopped the start.
- Q: And if no missing DLL is found? → A: The words stand without a name.
- Q: Other ways to end, such as the time limit? → A: As before, in the words that the starter reports, on one line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The report says what stopped the program (Priority: P1)

A person who builds a package reads the report and knows which file is missing.

**Why this priority**: "exited 1" sends them looking in the wrong place.

**Independent Test**: planted packages with stand-in programs; planted program files with a missing DLL.

**Acceptance Scenarios**:

1. **Given** a program that ends with 0xC0000135, **When** the package is checked, **Then** the FAIL line reads `exited 3221225781: <its message>` and ends with
   `[status 0xC0000135: a DLL it needs was not found]`.
2. **Given** a program whose DLL in the package needs a DLL that isn't there, **When** it is checked, **Then** the line names the missing DLL and the DLL that needs it.
3. **Given** a program that ends with 3, **When** it is checked, **Then** the line reads as before.
4. **Given** a program that crashes, **When** it is checked, **Then** the line ends with the hex number of its status and no other words.

### User Story 2 - The report leaves nothing out (Priority: P2)

**Why this priority**: a start that was never made must not count as passed.

**Independent Test**: a list of starts with one entry less.

**Acceptance Scenarios**:

1. **Given** fewer or more recorded starts than planned, **When** the package is checked, **Then** the check fails and names both numbers.
2. **Given** search path and Qt settings of the caller, **When** a program was started, **Then** they are what they were; what wasn't set is still not set.

### Edge Cases

- A program that returns -1 ends with 0xFFFFFFFF, so it has a status.
- A program file that can't be read as one has no list of DLLs: the words stand without a name.
- Several missing DLLs are all named, each once.
- A DLL that only the checking machine has in System32 isn't reported as missing: this check looks at one machine only.
- On Linux and macOS the check runs, but this feature's cases are those of Windows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An end with a status of 0xC0000000 or above MUST be recorded as its decimal number.
- **FR-002**: The FAIL line MUST keep the form `exited <number>: <message>` and, for such a status, end with `[status 0x…]`; for 0xC0000135 with
  `[status 0xC0000135: a DLL it needs was not found]`, with the names after a colon where they are known.
- **FR-003**: A DLL MUST be named only when it is needed at the start, isn't in the package's program folder and isn't part of Windows on the
  checking machine.
- **FR-004**: Every other exit code MUST be reported unchanged.
- **FR-005**: The check MUST fail when the number of recorded starts differs from the plan.
- **FR-006**: A recorded end MUST be one line, without tabs.
- **FR-007**: Search path, Qt variables and CMAKE_PREFIX_PATH of the caller MUST be the same after each start; the started program MUST see the clean ones, as before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Planted loader errors reported with their status: all (before: none; each read "exited 1").
- **SC-002**: Planted missing DLLs named: 2 of 2 (needed by the program itself, and by a DLL of the package). Present, system and later-loaded DLLs named: 0.
- **SC-003**: Ordinary exit codes whose line changed: 0.

## Assumptions

- MG-1734's test accepted 1 or the status; it now accepts only the status (research).
- The package report's other content, and the check of a good package, stay.
